//! The agent (AgentChan or Claude) behind this server. To it we are one stick; what it says
//! reaches the homes you tick. Its pass lives in a file of its own, out of every backup.

use crate::app::{lock, App, Push};
use crate::store::{now, Res};
use futures_util::{SinkExt, StreamExt};
use serde_json::{json, Value};
use std::io::Write;
use std::os::unix::fs::OpenOptionsExt;
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::Mutex;
use std::time::Duration;
use tokio::sync::mpsc::{unbounded_channel, UnboundedSender};
use tokio::sync::Notify;
use tokio_tungstenite::tungstenite::{self, client::IntoClientRequest, protocol::WebSocketConfig, Message};

const QUIET: Duration = Duration::from_secs(70);
/// As many as are kept for a stick that is away: what its box holds.
const UNREAD: usize = 4;
const BIGGEST: usize = 64 * 1024;
const SLOWEST: Duration = Duration::from_secs(60);

#[derive(Default)]
pub struct Agent {
    up: Mutex<Option<UnboundedSender<String>>>,
    /// Held while the list of unread messages is changed.
    unread: Mutex<()>,
    changed: Notify,
    connected: AtomicBool,
}

fn saved(app: &App) -> Option<(String, String)> {
    let v: Value = serde_json::from_slice(&std::fs::read(app.dir().join("agent.json")).ok()?).ok()?;
    Some((v["url"].as_str()?.into(), v["token"].as_str()?.into()))
}

pub fn address(app: &App) -> Option<String> {
    saved(app).map(|(url, _)| url)
}

pub fn connected(app: &App) -> bool {
    app.agent().connected.load(Ordering::Relaxed)
}

pub fn forget(app: &App) {
    let _ = std::fs::remove_file(app.dir().join("agent.json"));
    app.agent().changed.notify_one();
}

/// Pairs with a code the agent gave, the way a stick does.
pub async fn pair(app: &App, url: &str, code: &str) -> Res<()> {
    let url = url.trim().trim_end_matches('/');
    let url = if url.contains("://") { url.to_string() } else { format!("http://{url}") };
    if !url.starts_with("http://") && !url.starts_with("https://") {
        return Err("the address starts with http:// or https://".into());
    }
    let http = reqwest::Client::builder()
        .user_agent("M5PetStick")
        .redirect(reqwest::redirect::Policy::none())
        .timeout(Duration::from_secs(10))
        .build()?;
    let clean_code: String = code.trim().to_uppercase().chars().filter(|c| c.is_ascii_alphanumeric()).collect();
    let formatted_code = if clean_code.len() == 8 { format!("{}-{}", &clean_code[..4], &clean_code[4..]) } else { code.trim().to_uppercase() };
    let r = http
        .post(format!("{url}/api/desk/pair"))
        .json(&json!({ "code": formatted_code }))
        .send()
        .await
        .map_err(|_| "nothing answers at that address — check host and port")?;
    if !r.status().is_success() {
        return Err("it did not take that code: ask it for a new one".into());
    }
    let v: Value = r.json().await.map_err(|_| "that is not an agent")?;
    let token = v["token"].as_str().unwrap_or("");
    if !(16..68).contains(&token.len()) || !token.bytes().all(|b| b.is_ascii_alphanumeric() || b"-_.~+/=".contains(&b)) {
        return Err("that is not an agent".into());
    }
    let file = app.dir().join("agent.json");
    let _ = std::fs::remove_file(&file);
    std::fs::OpenOptions::new()
        .write(true)
        .create_new(true)
        .mode(0o600)
        .open(file)?
        .write_all(json!({ "url": url, "token": token }).to_string().as_bytes())?;
    app.log("paired with the agent");
    app.agent().changed.notify_one();
    Ok(())
}

fn ticked(app: &App, home: i64) -> bool {
    app.row(home).is_ok_and(|h| h.claude && !h.aside)
}

fn up(app: &App, m: Value) {
    if let Some(tx) = lock(&app.agent().up).as_ref() {
        let _ = tx.send(m.to_string());
    }
}

/// His event, passed up.
pub fn tell(app: &App, home: i64, event: &str, ago: i64) {
    if ticked(app, home) {
        up(app, json!({ "type": "event", "event": event, "data": { "ago": ago } }));
    }
}

/// Level 5 Push-to-Talk (no wake word): relays explicit talk press/release or speech text up to AgentChan.
pub fn talk(app: &App, home: i64, state: &str, text: &str) {
    if ticked(app, home) {
        up(app, json!({ "type": "talk", "home": home, "state": state, "text": text }));
    }
}

/// Level 5 Control: AgentChan commands to interact with the pet, games, StackChan, or Home Assistant.
pub fn parse_ctrl(m: &Value) -> Option<String> {
    let cmd = m["cmd"].as_str()?;
    const ALLOWED: [&str; 11] = ["feed", "pet", "play", "dance", "activity", "place", "cave", "say", "stackchan", "ha", "sleep"];
    if !ALLOWED.contains(&cmd) {
        return None;
    }
    let arg = m["arg"].as_u64().unwrap_or(0).min(65535);
    let say: String = m["say"].as_str().unwrap_or("").chars().filter(|c| c.is_ascii() && !c.is_control()).take(16).collect();
    Some(json!({ "type": "ctrl", "cmd": cmd, "arg": arg, "say": say }).to_string())
}

fn down_ctrl(app: &App, m: &Value) -> Res<()> {
    let Some(out) = parse_ctrl(m) else { return Ok(()) };
    for h in app.homes()? {
        if h.claude && !h.aside {
            app.push(h.id, Push::Send(out.clone()));
        }
    }
    Ok(())
}

/// Messages not read yet, oldest first: (id, what goes to the stick).
fn unread(app: &App) -> Vec<(String, String)> {
    app.get("unread").and_then(|v| serde_json::from_str(&v).ok()).unwrap_or_default()
}

fn keep(app: &App, list: &[(String, String)]) -> Res<()> {
    app.set("unread", Some(&serde_json::to_string(list)?))
}

/// What a home has still to read: a stick that was away gets it when it comes back.
pub fn waiting_for(app: &App, home: i64) -> Vec<String> {
    if !ticked(app, home) {
        return Vec::new();
    }
    unread(app).into_iter().map(|(_, out)| out).collect()
}

/// A message was read. The first one to read it says so.
pub fn ack(app: &App, home: i64, id: &str) {
    if !ticked(app, home) {
        return;
    }
    let _held = lock(&app.agent().unread);
    let mut list = unread(app);
    let n = list.len();
    list.retain(|(i, _)| i != id);
    if list.len() < n && keep(app, &list).is_ok() {
        up(app, json!({ "type": "ack", "id": id }));
    }
}

/// A message from the agent, cut to what a stick takes.
fn down(app: &App, m: &Value) -> Res<()> {
    let id = m["id"].as_str().unwrap_or("");
    if id.is_empty() || id.len() >= 48 || !id.bytes().all(|b| b.is_ascii_alphanumeric() || b == b'-' || b == b'_') {
        return Ok(());
    }
    let text: String = m["text"].as_str().unwrap_or("").chars().take(600).collect();
    // The stick wants "type" last: keys go out in ABC order.
    let out = json!({ "id": id, "text": text, "type": "text" }).to_string();
    {
        let _held = lock(&app.agent().unread);
        let mut list = unread(app);
        list.retain(|(i, _)| i != id);
        list.push((id.to_string(), out.clone()));
        let old = list.len().saturating_sub(UNREAD);
        list.drain(..old);
        keep(app, &list)?;
    }
    for h in app.homes()? {
        if h.claude && !h.aside {
            app.push(h.id, Push::Send(out.clone()));
        }
    }
    Ok(())
}

/// One connection, until it drops.
async fn link(app: &App, url: &str, token: &str) -> Result<(), tungstenite::Error> {
    let mut req = format!("{}/ws/desk", url.replacen("http", "ws", 1)).into_client_request()?;
    req.headers_mut().insert("Authorization", format!("Bearer {token}").parse().map_err(tungstenite::http::Error::from)?);
    let limits = WebSocketConfig::default().max_message_size(Some(BIGGEST));
    let connect = tokio_tungstenite::connect_async_with_config(req, Some(limits), false);
    let (mut ws, _) = tokio::time::timeout(Duration::from_secs(10), connect)
        .await
        .map_err(|_| tungstenite::Error::Io(std::io::ErrorKind::TimedOut.into()))??;
    let (tx, mut rx) = unbounded_channel();
    *lock(&app.agent().up) = Some(tx);
    app.agent().connected.store(true, Ordering::Relaxed);
    app.log("the agent is connected");
    loop {
        tokio::select! {
            m = tokio::time::timeout(QUIET, ws.next()) => {
                let Ok(Some(m)) = m else { return Ok(()) };
                let Message::Text(t) = m? else { continue };
                let v: Value = serde_json::from_str(&t).unwrap_or(Value::Null);
                match v["type"].as_str() {
                    Some("ping") => ws.send(Message::text(r#"{"type":"pong"}"#)).await?,
                    Some("text") => {
                        if let Err(e) = down(app, &v) {
                            eprintln!("agent at {}: {e}", now());
                        }
                    }
                    Some("ctrl") => {
                        if let Err(e) = down_ctrl(app, &v) {
                            eprintln!("agent ctrl at {}: {e}", now());
                        }
                    }
                    _ => {}
                }
            }
            Some(m) = rx.recv() => ws.send(Message::text(m)).await?,
        }
    }
}

/// Keeps the line to the agent open, for as long as the server runs.
pub async fn run(app: App) {
    let mut wait = Duration::from_secs(1);
    let mut said = false;
    loop {
        let Some((url, token)) = saved(&app) else {
            app.agent().changed.notified().await;
            continue;
        };
        tokio::select! {
            r = link(&app, &url, &token) => {
                if app.agent().connected.load(Ordering::Relaxed) {
                    (wait, said) = (Duration::from_secs(1), false);
                }
                if let (Err(e), false) = (&r, said) {
                    said = true;
                    app.log(&match e {
                        tungstenite::Error::Http(h) if h.status() == 401 => "the agent refused the pass: pair again".into(),
                        e => format!("the agent cannot be reached: {e}"),
                    });
                }
            }
            _ = app.agent().changed.notified() => wait = Duration::ZERO,
        }
        *lock(&app.agent().up) = None;
        app.agent().connected.store(false, Ordering::Relaxed);
        tokio::select! {
            _ = tokio::time::sleep(wait) => {}
            _ = app.agent().changed.notified() => {}
        }
        wait = (wait * 2).clamp(Duration::from_secs(1), SLOWEST);
    }
}
