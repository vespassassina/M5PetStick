//! Spoken commands: the stick sends sound, a speech endpoint gives text, the pet gets a command.

mod common;
use axum::body::Bytes;
use axum::http::HeaderMap;
use axum::routing::post;
use common::*;
use futures_util::SinkExt;
use petstick::voice::{save, Config, Mode};
use serde_json::{json, Value};
use std::sync::{Arc, Mutex};
use tokio_tungstenite::tungstenite::Message;

/// What the made-up endpoint was sent: the key, the model, the file.
type Got = Arc<Mutex<(String, String, Vec<u8>)>>;

/// One part of a multipart body: what lies between its headers and the next boundary.
fn part(body: &[u8], name: &str) -> Vec<u8> {
    let find = |hay: &[u8], needle: &[u8]| hay.windows(needle.len()).position(|w| w == needle);
    let boundary = [b"\r\n", &body[..find(body, b"\r\n").unwrap()]].concat();
    let from = find(body, format!("name=\"{name}\"").as_bytes()).unwrap();
    let from = from + find(&body[from..], b"\r\n\r\n").unwrap() + 4;
    body[from..from + find(&body[from..], &boundary).unwrap()].to_vec()
}

async fn endpoint(answer: &'static str) -> (String, Got) {
    let got: Got = Arc::default();
    let seen = got.clone();
    let router = axum::Router::new().route(
        "/v1/audio/transcriptions",
        post(move |h: HeaderMap, body: Bytes| {
            let seen = seen.clone();
            async move {
                let key = h.get("authorization").and_then(|v| v.to_str().ok()).unwrap_or("").to_string();
                let model = String::from_utf8_lossy(&part(&body, "model")).into_owned();
                *seen.lock().unwrap() = (key, model, part(&body, "file"));
                axum::Json(json!({ "text": answer }))
            }
        }),
    );
    let l = tokio::net::TcpListener::bind("127.0.0.1:0").await.unwrap();
    let url = format!("http://{}/v1/audio/transcriptions", l.local_addr().unwrap());
    tokio::spawn(async move { axum::serve(l, router).await.unwrap() });
    (url, got)
}

fn custom(url: &str) -> Config {
    Config { mode: Mode::Custom, url: url.into(), api_key: "sk-secret".into(), model: "whisper-1".into() }
}

/// Speaks: two pieces of ADPCM, as the stick sends them.
async fn speak(ws: &mut Ws) {
    for flags in [1u8, 2] {
        let mut m = vec![b'V', flags];
        m.extend([0x17u8; 2000]);
        ws.send(Message::binary(m)).await.unwrap();
    }
}

async fn stick(s: &Server) -> Ws {
    let token = s.pair().await;
    let mut ws = s.connect(&token).await.unwrap();
    hello(&mut ws, "pip").await;
    ws
}

fn ctrl(v: &Value) -> (String, u64, String) {
    assert_eq!(v["type"], "ctrl", "{v}");
    (v["cmd"].as_str().unwrap().into(), v["arg"].as_u64().unwrap(), v["say"].as_str().unwrap().into())
}

#[tokio::test]
async fn a_spoken_word_becomes_a_command() {
    let (url, got) = endpoint("Feed him, please.").await;
    let s = start().await;
    save(&s.app, &custom(&url)).unwrap();
    let mut ws = stick(&s).await;
    speak(&mut ws).await;
    assert_eq!(ctrl(&next(&mut ws).await), ("say".into(), 0, "feed".into()));
    assert_eq!(ctrl(&next(&mut ws).await).0, "feed");

    let (key, model, file) = got.lock().unwrap().clone();
    assert_eq!((key.as_str(), model.as_str()), ("Bearer sk-secret", "whisper-1"));
    assert_eq!(&file[..4], b"RIFF");
    assert_eq!(file.len(), 44 + 2 * 2000 * 2 * 2, "both pieces, 16 bit");
    assert_eq!(u32::from_le_bytes(file[24..28].try_into().unwrap()), 16000);
}

#[tokio::test]
async fn words_he_does_not_know_are_shown_back() {
    let (url, _) = endpoint("Open the window.").await;
    let s = start().await;
    save(&s.app, &custom(&url)).unwrap();
    let mut ws = stick(&s).await;
    speak(&mut ws).await;
    assert_eq!(ctrl(&next(&mut ws).await), ("say".into(), 0, "open the window?".into()));
}

#[tokio::test]
async fn with_speech_off_or_broken_he_says_so() {
    let s = start().await;
    let mut ws = stick(&s).await;
    speak(&mut ws).await;
    assert_eq!(ctrl(&next(&mut ws).await).2, "no speech set");

    save(&s.app, &custom("http://127.0.0.1:1/v1/audio/transcriptions")).unwrap();
    speak(&mut ws).await;
    assert_eq!(ctrl(&next(&mut ws).await).2, "speech is down");
}

#[tokio::test]
async fn the_speech_page_never_shows_the_key() {
    let s = start().await;
    save(&s.app, &custom("http://example.invalid/v1/audio/transcriptions")).unwrap();
    let c = reqwest::Client::builder().redirect(reqwest::redirect::Policy::none()).build().unwrap();
    let r = c.get(s.url("/system/speech")).send().await.unwrap();
    assert!(r.status().is_redirection(), "locked without the password");
    let r = c.post(s.url("/login")).form(&[("password", "correct horse")]).send().await.unwrap();
    let cookie = r.headers()["set-cookie"].to_str().unwrap().split(';').next().unwrap().to_string();
    let page = c.get(s.url("/system/speech")).header("cookie", &cookie).send().await.unwrap().text().await.unwrap();
    assert!(page.contains("example.invalid") && !page.contains("sk-secret"));

    // a blank key keeps the old one
    let form = [("mode", "2"), ("url", "http://other.invalid/t"), ("api_key", ""), ("model", "")];
    c.post(s.url("/system/speech")).header("cookie", &cookie).form(&form).send().await.unwrap();
    let cfg = petstick::voice::load(&s.app).unwrap();
    assert_eq!((cfg.url.as_str(), cfg.api_key.as_str()), ("http://other.invalid/t", "sk-secret"));
}
