#![allow(dead_code)]
use futures_util::{SinkExt, StreamExt};
use petstick::App;
use serde_json::{json, Value};
use std::time::Duration;
use tokio_tungstenite::tungstenite::{client::IntoClientRequest, Message};

pub type Ws = tokio_tungstenite::WebSocketStream<tokio_tungstenite::MaybeTlsStream<tokio::net::TcpStream>>;

pub struct Server {
    pub app: App,
    pub addr: String,
    pub dir: tempfile::TempDir,
}

pub async fn start() -> Server {
    let dir = tempfile::tempdir().unwrap();
    let app = App::open(dir.path(), chrono_tz::Europe::Rome).unwrap();
    let listener = tokio::net::TcpListener::bind("127.0.0.1:0").await.unwrap();
    let addr = listener.local_addr().unwrap().to_string();
    let router = petstick::router(app.clone());
    tokio::spawn(petstick::agent::run(app.clone()));
    tokio::spawn(async move { axum::serve(listener, router).await.unwrap() });
    Server { app, addr, dir }
}

impl Server {
    pub fn url(&self, path: &str) -> String {
        format!("http://{}{}", self.addr, path)
    }

    /// Pairs a made-up stick and gives back its pass.
    pub async fn pair(&self) -> String {
        let code = self.app.new_code(None).unwrap();
        self.pair_with(&code).await.unwrap()
    }

    pub async fn pair_with(&self, code: &str) -> Option<String> {
        let r = reqwest::Client::new().post(self.url("/api/desk/pair")).json(&json!({ "code": code })).send().await.unwrap();
        if !r.status().is_success() {
            return None;
        }
        Some(r.json::<Value>().await.unwrap()["token"].as_str().unwrap().to_string())
    }

    pub async fn connect(&self, token: &str) -> Option<Ws> {
        let mut req = format!("ws://{}/ws/desk", self.addr).into_client_request().unwrap();
        req.headers_mut().insert("Authorization", format!("Bearer {token}").parse().unwrap());
        let (mut ws, _) = tokio_tungstenite::connect_async(req).await.ok()?;
        assert_eq!(next(&mut ws).await["type"], "hub");
        Some(ws)
    }
}

/// The next message that is not a ping.
pub async fn next(ws: &mut Ws) -> Value {
    loop {
        let m = tokio::time::timeout(Duration::from_secs(5), ws.next()).await.expect("no message").unwrap().unwrap();
        if let Message::Text(t) = m {
            let v: Value = serde_json::from_str(&t).unwrap();
            if v["type"] != "ping" {
                return v;
            }
        }
    }
}

pub async fn say(ws: &mut Ws, v: Value) {
    ws.send(Message::text(v.to_string())).await.unwrap();
}

pub fn pet(name: &str) -> Value {
    json!({ "type": "pet", "gen": 0, "name": name, "stage": "Baby", "doing": "playing", "place": "island",
            "id": 7, "food": 90, "rest": 80, "fun": 70, "love": 60, "battery": 50, "fw": "1.1.0",
            "bright": 2, "sound": 1, "claude": 1, "cfg_age": 100000 })
}

/// Says who he is and reads until the server has nothing more to ask.
pub async fn hello(ws: &mut Ws, name: &str) {
    say(ws, pet(name)).await;
    let ask = next(ws).await; // the first of the day: his save
    assert_eq!(ask["type"], "want");
    say(ws, json!({ "type": "save", "data": "ab".repeat(136) })).await;
}

pub async fn news(ws: &mut Ws, n: u32, what: &str, line: &str) {
    say(ws, json!({ "type": "news", "n": n, "what": what, "line": line, "ago": 5 })).await;
    let got = next(ws).await;
    assert_eq!((got["type"].as_str(), got["n"].as_u64()), (Some("got"), Some(n as u64)));
}

/// Sends one picture, whole, the way the stick does.
pub async fn picture(ws: &mut Ws, seq: u32, sum: u32, colour: u16) {
    say(ws, json!({ "type": "shot", "seq": seq, "sum": sum, "year": 2026, "month": 12, "day": 30, "hour": 10, "minute": 5, "who": 2 })).await;
    let r = next(ws).await;
    if r["type"] == "have" {
        return;
    }
    assert_eq!(r["type"], "want");
    let pixels: Vec<u8> = colour.to_le_bytes().iter().cycle().take(240 * 135 * 2).copied().collect();
    for (i, part) in pixels.chunks(1024).enumerate() {
        let mut m = vec![b'P'];
        m.extend(seq.to_le_bytes());
        m.extend((i as u32 * 1024).to_le_bytes());
        m.extend(part);
        ws.send(Message::binary(m)).await.unwrap();
    }
    assert_eq!(next(ws).await["type"], "have");
}
