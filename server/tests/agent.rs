//! The agent behind the server: a made-up AgentChan, two sticks.
mod common;

use axum::extract::ws::{Message, WebSocket, WebSocketUpgrade};
use axum::extract::State;
use axum::http::{HeaderMap, StatusCode};
use axum::response::{IntoResponse, Response};
use axum::routing::{get, post};
use axum::{Json, Router};
use common::{next, say, start};
use serde_json::{json, Value};
use std::sync::{Arc, Mutex};
use std::time::Duration;
use tokio::sync::mpsc::{unbounded_channel, UnboundedReceiver, UnboundedSender};

const TOKEN: &str = "brain-pass-0123456789abcdef";

#[derive(Clone)]
struct Brain {
    heard: UnboundedSender<Value>,
    speak: Arc<Mutex<Option<UnboundedReceiver<Value>>>>,
}

async fn pair(Json(b): Json<Value>) -> Response {
    if b["code"] == "GOOD-CODE" {
        Json(json!({ "token": TOKEN })).into_response()
    } else {
        StatusCode::BAD_REQUEST.into_response()
    }
}

async fn desk(State(b): State<Brain>, h: HeaderMap, ws: WebSocketUpgrade) -> Response {
    if h.get("authorization").and_then(|v| v.to_str().ok()) != Some(&format!("Bearer {TOKEN}")) {
        return StatusCode::UNAUTHORIZED.into_response();
    }
    ws.on_upgrade(move |s| talk(s, b))
}

async fn talk(mut s: WebSocket, b: Brain) {
    let mut speak = b.speak.lock().unwrap().take().expect("one connection");
    loop {
        tokio::select! {
            out = speak.recv() => { let Some(v) = out else { return }; s.send(Message::Text(v.to_string().into())).await.unwrap(); }
            m = s.recv() => match m {
                Some(Ok(Message::Text(t))) => { let _ = b.heard.send(serde_json::from_str(&t).unwrap()); }
                Some(Ok(_)) => {}
                _ => return,
            }
        }
    }
}

async fn brain() -> (String, UnboundedSender<Value>, UnboundedReceiver<Value>) {
    let (heard, hears) = unbounded_channel();
    let (says, speak) = unbounded_channel();
    let r = Router::new()
        .route("/api/desk/pair", post(pair))
        .route("/ws/desk", get(desk))
        .with_state(Brain { heard, speak: Arc::new(Mutex::new(Some(speak))) });
    let l = tokio::net::TcpListener::bind("127.0.0.1:0").await.unwrap();
    let url = format!("http://{}", l.local_addr().unwrap());
    tokio::spawn(async move { axum::serve(l, r).await.unwrap() });
    (url, says, hears)
}

async fn hear(r: &mut UnboundedReceiver<Value>) -> Value {
    tokio::time::timeout(Duration::from_secs(5), r.recv()).await.expect("the agent heard nothing").unwrap()
}

#[tokio::test]
async fn what_it_says_reaches_the_ticked_home_only() {
    let (url, says, mut hears) = brain().await;
    let s = start().await;
    assert!(petstick::agent::pair(&s.app, &url, "BAD0-CODE").await.is_err());
    petstick::agent::pair(&s.app, &url, "good-code").await.unwrap();

    let (a, b) = (s.pair().await, s.pair().await);
    let mut a = s.connect(&a).await.unwrap();
    let mut b = s.connect(&b).await.unwrap();

    says.send(json!({ "type": "ping" })).unwrap();
    assert_eq!(hear(&mut hears).await, json!({ "type": "pong" }));

    says.send(json!({ "type": "hello", "name": "desk" })).unwrap();
    says.send(json!({ "type": "text", "id": "m1", "text": "dinner is ready" })).unwrap();
    assert_eq!(next(&mut a).await, json!({ "id": "m1", "text": "dinner is ready", "type": "text" }));

    // B was not ticked: his ack and his events stay here.
    say(&mut b, json!({ "type": "ack", "id": "m1" })).await;
    say(&mut b, json!({ "type": "event", "event": "pet_grew", "data": { "ago": 1 } })).await;
    say(&mut a, json!({ "type": "ack", "id": "m1" })).await;
    say(&mut a, json!({ "type": "ack", "id": "m1" })).await;
    say(&mut a, json!({ "type": "event", "event": "pet_hatched", "data": { "ago": 3 } })).await;
    assert_eq!(hear(&mut hears).await, json!({ "type": "ack", "id": "m1" }));
    assert_eq!(hear(&mut hears).await, json!({ "type": "event", "event": "pet_hatched", "data": { "ago": 3 } }));
    assert!(tokio::time::timeout(Duration::from_millis(300), next(&mut b)).await.is_err(), "B heard it");
}

#[tokio::test]
async fn paired_from_system_and_the_pass_is_never_shown() {
    let (url, _says, _hears) = brain().await;
    let s = start().await;
    let c = reqwest::Client::builder().redirect(reqwest::redirect::Policy::none()).build().unwrap();
    let form = [("agent", url.as_str()), ("code", "GOOD-CODE")];
    let r = c.post(s.url("/system/basics")).form(&form).send().await.unwrap();
    assert!(r.status().is_redirection(), "no password, no setting");
    assert!(petstick::agent::address(&s.app).is_none());

    let r = c.post(s.url("/login")).form(&[("password", "test-password-1")]).send().await.unwrap();
    let cookie = r.headers()["set-cookie"].to_str().unwrap().split(';').next().unwrap().to_string();
    let page = c.post(s.url("/system/basics")).header("cookie", &cookie).form(&form).send().await.unwrap().text().await.unwrap();
    assert!(page.contains(&url) && !page.contains(TOKEN));
    assert_eq!(petstick::agent::address(&s.app), Some(url));
    let tar = s.dir.path().join("full.tar");
    s.app.full_backup(&tar).unwrap();
    let full = std::fs::read(tar).unwrap();
    assert!(!full.windows(TOKEN.len()).any(|w| w == TOKEN.as_bytes()), "the pass is in the backup");

    c.post(s.url("/system/basics")).header("cookie", &cookie).form(&[("forget", "1")]).send().await.unwrap();
    assert!(petstick::agent::address(&s.app).is_none());
}

#[tokio::test]
async fn what_it_said_while_the_stick_was_away_arrives_when_it_is_back() {
    let (url, says, mut hears) = brain().await;
    let s = start().await;
    petstick::agent::pair(&s.app, &url, "good-code").await.unwrap();
    let t = s.pair().await;
    let id = s.app.homes().unwrap()[0].id;
    s.app.set_flags(id, false, true).unwrap();
    while !petstick::agent::connected(&s.app) {
        tokio::time::sleep(Duration::from_millis(20)).await;
    }
    says.send(json!({ "type": "text", "id": "m1", "text": "hello" })).unwrap();
    tokio::time::sleep(Duration::from_millis(200)).await;
    let mut ws = s.connect(&t).await.unwrap();
    assert_eq!(next(&mut ws).await["text"], "hello");
    say(&mut ws, json!({ "type": "ack", "id": "m1" })).await;
    assert_eq!(hear(&mut hears).await, json!({ "type": "ack", "id": "m1" }));
}
