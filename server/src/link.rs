//! What a stick says and hears. The same two doors AgentChan has, so a stick needs no second way.

use crate::tree;
use crate::agent;
use crate::voice;
use crate::app::{lock, App, Push};
use crate::store::{now, Res, Shot, SHOT_BYTES};
use axum::extract::ws::{Message, WebSocket, WebSocketUpgrade};
use axum::extract::State;
use axum::http::{HeaderMap, StatusCode};
use axum::response::{IntoResponse, Response};
use axum::Json;
use serde_json::{json, Value};
use std::sync::atomic::{AtomicU64, Ordering};
use std::sync::Mutex;
use std::time::Duration;
use tokio::sync::mpsc::unbounded_channel;
use tokio::time::Instant;

const PING: Duration = Duration::from_secs(25);
const QUIET: Duration = Duration::from_secs(70);
const BIGGEST: usize = 8 * 1024;

pub async fn pair(State(app): State<App>, Json(body): Json<Value>) -> Response {
    match app.pair(body["code"].as_str().unwrap_or("")) {
        Ok(token) => Json(json!({ "token": token })).into_response(),
        Err(true) => StatusCode::TOO_MANY_REQUESTS.into_response(),
        Err(false) => StatusCode::BAD_REQUEST.into_response(),
    }
}

pub async fn desk(State(app): State<App>, headers: HeaderMap, ws: WebSocketUpgrade) -> Response {
    let token = headers.get("authorization").and_then(|v| v.to_str().ok()).and_then(|v| v.strip_prefix("Bearer "));
    match token.and_then(|t| app.home_of(t)) {
        Some(home) => ws.max_message_size(BIGGEST).on_upgrade(move |s| talk(app, home, s)),
        None => StatusCode::UNAUTHORIZED.into_response(),
    }
}

/// A word from the stick, cut to size. It is text, never anything else.
fn word(v: &Value, max: usize) -> String {
    v.as_str().unwrap_or("").chars().filter(|c| !c.is_control()).take(max).collect()
}

fn number(v: &Value) -> i64 {
    v.as_i64().unwrap_or(0)
}

/// What one connection is in the middle of.
#[derive(Default)]
struct Turn {
    shot: Option<(Shot, Vec<u8>)>,
    /// Why a save was asked for.
    save: Option<&'static str>,
    restoring: bool,
    /// A recording on its way.
    voice: Vec<u8>,
}

/// A save as hex. Room to grow: the stick's save (core/save.h) gets longer as he does.
fn save_word(v: &Value) -> Option<&str> {
    v.as_str().filter(|s| (16..=4096).contains(&s.len()) && s.bytes().all(|b| b.is_ascii_hexdigit()))
}

/// Settings or a save that wait for him.
fn waiting(app: &App, id: i64, turn: &mut Turn, out: &mut Vec<Value>) -> Res<()> {
    let home = app.home(id)?;
    if let Some(set) = home.get("set")? {
        let mut m: Value = serde_json::from_str(&set)?;
        m["type"] = json!("set");
        m.as_object_mut().map(|o| o.remove("at"));
        out.push(m);
    }
    if let Some(tune) = home.get("tune")? {
        out.push(json!({ "type": "tune", "tune": tune }));
    }
    if home.get("come")?.is_some() {
        out.push(json!({ "type": "come" }));
        home.set("come", None)?;
    }
    if home.get("restore")?.is_some() && !turn.restoring {
        turn.restoring = true;
        turn.save = Some("before restore");
        out.push(json!({ "type": "want", "save": 1 }));
    }
    Ok(())
}

fn heard(app: &App, id: i64, turn: &mut Turn, m: &Value) -> Res<Vec<Value>> {
    let mut out = Vec::new();
    let home = app.home(id)?;
    let today = app.local(now()).format("%Y-%m-%d").to_string();
    match m["type"].as_str().unwrap_or("") {
        "pet" => {
            let name = word(&m["name"], 16);
            home.saw(number(&m["id"]).max(0), number(&m["gen"]).clamp(0, 10_000), &name, &word(&m["stage"], 16), m)?;
            app.name_home(id, &name)?;
            crate::channels::battery(app, id, &m["battery"]);
            // A change made on the stick after the one on the page wins.
            if let Some(set) = home.get("set")? {
                let at = serde_json::from_str::<Value>(&set)?["at"].as_i64().unwrap_or(0);
                if m["cfg_age"].as_i64().is_some_and(|age| now() - age > at) {
                    home.set("set", None)?;
                }
            }
            waiting(app, id, turn, &mut out)?;
            if turn.save.is_none() && !home.has_save_of(&today)? {
                turn.save = Some("night");
                out.push(json!({ "type": "want", "save": 1 }));
            }
        }
        "news" => {
            let at = match m["at"].as_i64() {
                Some(at) if at > 1_700_000_000 && at <= now() + 3600 => at,
                _ => now() - number(&m["ago"]).clamp(0, 30 * 86400),
            };
            let n = number(&m["n"]).max(0);
            home.add_news(at, n, &word(&m["what"], 20), &word(&m["line"], 80), &word(&m["place"], 24), number(&m["shot"]).max(0), &word(&m["album"], 16))?;
            out.push(json!({ "type": "got", "n": n }));
        }
        "event" => {
            let what = word(&m["event"], 20);
            let ago = number(&m["data"]["ago"]).clamp(0, 30 * 86400);
            home.add_news(now() - ago, 0, what.trim_start_matches("pet_"), "", "", 0, "")?;
            agent::tell(app, id, &what, ago);
            crate::channels::event(app, id, &what, ago);
        }
        "tree" => {
            let data = m["data"].as_str().filter(|s| s.len() <= tree::MOST && s.len() % 8 == 0 && s.bytes().all(|b| b.is_ascii_hexdigit()));
            if let (Some(data), Some(gen)) = (data, home.gen_of(number(&m["id"]).max(0))?) {
                home.keep_tree(gen, &today, number(&m["day"]).clamp(1, 0x3fff), data)?;
            }
        }
        "shot" => {
            let (seq, sum) = (number(&m["seq"]) as u32, number(&m["sum"]) as u32);
            if home.has_shot(seq, sum)? {
                out.push(json!({ "type": "have", "seq": seq }));
            } else {
                let stamp = format!(
                    "{:04}-{:02}-{:02} {:02}:{:02}",
                    number(&m["year"]), number(&m["month"]), number(&m["day"]), number(&m["hour"]), number(&m["minute"])
                );
                turn.shot = Some((Shot { seq, sum, stamp, who: number(&m["who"]) }, Vec::new()));
                out.push(json!({ "type": "want", "seq": seq }));
            }
        }
        "save" => {
            if let (Some(why), Some(data)) = (turn.save.take(), save_word(&m["data"])) {
                home.add_save(&today, data, why)?;
                if why == "before restore" {
                    turn.restoring = false;
                    if let Some(want) = home.get("restore")? {
                        // Sent once. A lost answer must not put it back again and again.
                        home.set("restore", None)?;
                        match want.parse().ok().and_then(|w| home.save_hex(w).ok()) {
                            Some(data) => out.push(json!({ "type": "load", "data": data })),
                            None => home.log("the save to put back is gone"),
                        }
                    }
                } else {
                    waiting(app, id, turn, &mut out)?;
                }
            }
        }
        "loaded" => {
            home.log(if m["ok"] == true { "a save was put back" } else { "the stick would not take the save: try another" });
        }
        "was_set" => home.set("set", None)?,
        "tuned" => home.set("tune", None)?,
        "ack" => agent::ack(app, id, &word(&m["id"], 48)),
        "talk" => agent::talk(app, id, &word(&m["state"], 16), &word(&m["text"], 200)),
        _ => {}
    }
    Ok(out)
}

/// A piece of a recording: 'V', flags (1 first, 2 last), ADPCM.
fn sound(app: &App, id: i64, turn: &mut Turn, b: &[u8]) {
    let [_, flags, data @ ..] = b else { return };
    if flags & 1 != 0 {
        turn.voice.clear();
    } else if turn.voice.is_empty() {
        return; // the start was lost
    }
    if turn.voice.len() + data.len() > voice::MOST {
        turn.voice.clear();
        return;
    }
    turn.voice.extend_from_slice(data);
    if flags & 2 != 0 {
        voice::hear(app, id, std::mem::take(&mut turn.voice));
    }
}

/// A piece of a picture: 'P', its number, where it goes, and the bytes. All low byte first.
fn piece(app: &App, id: i64, turn: &mut Turn, b: &[u8]) -> Res<Option<Value>> {
    if b.first() == Some(&b'V') {
        sound(app, id, turn, b);
        return Ok(None);
    }
    let Some((shot, pixels)) = turn.shot.as_mut() else { return Ok(None) };
    if b.len() < 10 || b[0] != b'P' {
        return Ok(None);
    }
    let seq = u32::from_le_bytes(b[1..5].try_into()?);
    let at = u32::from_le_bytes(b[5..9].try_into()?) as usize;
    let data = &b[9..];
    if seq != shot.seq || at != pixels.len() || at + data.len() > SHOT_BYTES {
        turn.shot = None; // out of step: he offers it again next time
        return Ok(None);
    }
    pixels.extend_from_slice(data);
    if pixels.len() < SHOT_BYTES {
        return Ok(None);
    }
    let picture = app.home(id)?.add_shot(shot, pixels)?;
    if picture > 0 {
        crate::channels::shot(app, id, picture, shot.who);
    }
    turn.shot = None;
    Ok(Some(json!({ "type": "have", "seq": seq })))
}

async fn talk(app: App, id: i64, mut ws: WebSocket) {
    static LINKS: AtomicU64 = AtomicU64::new(1);
    let link = LINKS.fetch_add(1, Ordering::Relaxed);
    let (tx, mut rx) = unbounded_channel();
    app.join(id, link, tx);
    app.seen(id);
    let turn = Mutex::new(Turn::default());
    let mut last = Instant::now();
    let mut ping = tokio::time::interval(PING);
    ping.tick().await;

    let mut out: Vec<String> = vec![json!({ "type": "hub", "v": 1 }).to_string()];
    out.extend(agent::waiting_for(&app, id));
    'all: loop {
        for m in out.drain(..) {
            if ws.send(Message::Text(m.into())).await.is_err() {
                break 'all;
            }
        }
        tokio::select! {
            m = ws.recv() => {
                let Some(Ok(m)) = m else { break };
                last = Instant::now();
                let done = match m {
                    Message::Text(t) => {
                        let v: Value = serde_json::from_str(&t).unwrap_or(Value::Null);
                        heard(&app, id, &mut lock(&turn), &v)
                    }
                    Message::Binary(b) => piece(&app, id, &mut lock(&turn), &b).map(|m| m.into_iter().collect()),
                    Message::Close(_) => break,
                    _ => Ok(Vec::new()),
                };
                match done {
                    Ok(v) => out.extend(v.iter().map(Value::to_string)),
                    Err(e) => {
                        eprintln!("home {id}: {e}");
                        if let Ok(h) = app.home(id) {
                            h.log(&format!("could not keep what the stick said: {e}"));
                        }
                    }
                }
            }
            p = rx.recv() => match p {
                Some(Push::Send(m)) => out.push(m),
                Some(Push::Look) => {
                    let mut v = Vec::new();
                    if let Err(e) = waiting(&app, id, &mut lock(&turn), &mut v) {
                        eprintln!("home {id}: {e}");
                    }
                    out.extend(v.iter().map(Value::to_string));
                }
                Some(Push::End) | None => break,
            },
            _ = ping.tick() => {
                if last.elapsed() > QUIET { break }
                out.push(json!({ "type": "ping" }).to_string());
            }
        }
    }
    app.seen(id);
    app.leave(id, link);
}
