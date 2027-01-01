//! Spoken commands: the stick sends sound, a speech endpoint gives text, the pet gets a command.

mod common;
use axum::body::Bytes;
use axum::http::HeaderMap;
use axum::routing::post;
use common::*;
use futures_util::SinkExt;
use petstick::director;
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

// ---- words he does not know, and a brain that does ----

/// A made-up AI: what it was asked, and it always answers `text`.
async fn brain(text: &'static str) -> (String, Arc<Mutex<Vec<String>>>) {
    let asked: Arc<Mutex<Vec<String>>> = Arc::default();
    let seen = asked.clone();
    let router = axum::Router::new().route(
        "/v1/messages",
        post(move |axum::Json(q): axum::Json<Value>| {
            let seen = seen.clone();
            async move {
                seen.lock().unwrap().push(q["messages"][0]["content"].as_str().unwrap_or("").into());
                axum::Json(json!({ "content": [{ "text": text }], "usage": { "input_tokens": 100, "output_tokens": 20 } }))
            }
        }),
    );
    let l = tokio::net::TcpListener::bind("127.0.0.1:0").await.unwrap();
    let url = format!("http://{}/v1/messages", l.local_addr().unwrap());
    tokio::spawn(async move { axum::serve(l, router).await.unwrap() });
    (url, asked)
}

fn with_brain(s: &Server, url: &str, daily_limit_cents: u32) {
    let cfg = director::Config { enabled: true, endpoint: url.into(), daily_limit_cents, ..Default::default() };
    director::save(&s.app, &cfg).unwrap();
}

/// Speaks once to a Hub that hears `heard` and whose AI answers `reply`.
async fn talk(heard: &'static str, reply: &'static str, limit: u32) -> (Server, Ws, Arc<Mutex<Vec<String>>>) {
    let (speech, _) = endpoint(heard).await;
    let (ai, asked) = brain(reply).await;
    let s = start().await;
    save(&s.app, &custom(&speech)).unwrap();
    with_brain(&s, &ai, limit);
    let mut ws = stick(&s).await;
    speak(&mut ws).await;
    (s, ws, asked)
}

#[tokio::test]
async fn unknown_words_go_to_the_brain() {
    let (_s, mut ws, asked) = talk("I am starving.", r#"{"cmd":"feed","say":"yum, thanks!"}"#, 10).await;
    assert_eq!(ctrl(&next(&mut ws).await), ("say".into(), 0, "yum, thanks!".into()));
    assert_eq!(ctrl(&next(&mut ws).await), ("feed".into(), 0, "".into()));
    let asked = asked.lock().unwrap();
    assert_eq!(asked.len(), 1);
    assert!(asked[0].contains("I am starving."), "{}", asked[0]);
}

#[tokio::test]
async fn the_brain_can_send_him_to_a_city_or_only_reply() {
    let (_s, mut ws, _) = talk("Show me the leaning tower.", r#"Sure! {"cmd":"pisa","say":""}"#, 10).await;
    assert_eq!(ctrl(&next(&mut ws).await), ("say".into(), 0, "pisa".into()));
    assert_eq!(ctrl(&next(&mut ws).await), ("place".into(), 2, "".into()));

    let (_s, mut ws, _) = talk("How are you?", r#"{"cmd":"none","say":"happy to see you and more"}"#, 10).await;
    assert_eq!(ctrl(&next(&mut ws).await), ("say".into(), 0, "happy to see you".into()));
}

#[tokio::test]
async fn known_words_and_silence_never_reach_the_brain() {
    let (_s, mut ws, asked) = talk("Feed him.", r#"{"cmd":"dance","say":"no"}"#, 10).await;
    assert_eq!(ctrl(&next(&mut ws).await).2, "feed");
    assert_eq!(ctrl(&next(&mut ws).await).0, "feed");
    assert_eq!(asked.lock().unwrap().len(), 0);

    let (_s, mut ws, asked) = talk("...", r#"{"cmd":"dance","say":"no"}"#, 10).await;
    assert_eq!(ctrl(&next(&mut ws).await).2, "heard nothing");
    assert_eq!(asked.lock().unwrap().len(), 0);
}

#[tokio::test]
async fn at_the_limit_or_with_a_bad_answer_the_words_come_back() {
    let (_s, mut ws, asked) = talk("Open the window.", r#"{"cmd":"dance","say":"ok"}"#, 0).await;
    assert_eq!(ctrl(&next(&mut ws).await).2, "open the window?");
    assert_eq!(asked.lock().unwrap().len(), 0);

    for bad in ["I will dance!", r#"{"cmd":"stackchan","say":"hi"}"#, r#"{"cmd":"none","say":""}"#] {
        let (_s, mut ws, asked) = talk("Open the window.", bad, 10).await;
        assert_eq!(ctrl(&next(&mut ws).await).2, "open the window?", "{bad}");
        assert_eq!(asked.lock().unwrap().len(), 1);
    }
}

// ---- what was said is written down ----

fn talked(s: &Server) -> Vec<(String, String)> {
    let home = s.app.home(s.app.homes().unwrap()[0].id).unwrap();
    home.talk_lines().unwrap().into_iter().map(|(_, what, back)| (what, back)).collect()
}

async fn ai_page(s: &Server) -> String {
    let c = reqwest::Client::builder().redirect(reqwest::redirect::Policy::none()).build().unwrap();
    let r = c.post(s.url("/login")).form(&[("password", "correct horse")]).send().await.unwrap();
    let cookie = r.headers()["set-cookie"].to_str().unwrap().split(';').next().unwrap().to_string();
    c.get(s.url("/system/ai")).header("cookie", &cookie).send().await.unwrap().text().await.unwrap()
}

#[tokio::test]
async fn a_known_word_is_written_down() {
    let (s, mut ws, _) = talk("Go to <Rome>.", "unused", 10).await;
    next(&mut ws).await;
    assert_eq!(talked(&s), [("heard \"Go to <Rome>.\"".into(), "\"place\", rome (known word)".into())]);
    let page = ai_page(&s).await;
    assert!(page.contains("Go to &lt;Rome&gt;.") && !page.contains("<Rome>"), "shown, and escaped");
}

#[tokio::test]
async fn the_ai_and_what_came_of_it_are_written_down() {
    let (s, mut ws, _) = talk("I am starving.", r#"{"cmd":"feed","say":"yum, thanks!"}"#, 10).await;
    next(&mut ws).await;
    let log = talked(&s);
    assert_eq!(log.len(), 2, "{log:?}");
    assert!(log[0].0.contains("Your human said to you") && log[0].1.contains(r#""cmd":"feed""#), "{log:?}");
    assert_eq!(log[1], ("heard \"I am starving.\"".into(), "\"yum, thanks!\", feed (AI)".into()));
}

#[tokio::test]
async fn the_log_keeps_the_last_hundred() {
    let s = start().await;
    let _ws = stick(&s).await;
    let home = s.app.home(s.app.homes().unwrap()[0].id).unwrap();
    for i in 0..105 {
        home.talked(&format!("{i}"), &"x".repeat(900));
    }
    let log = home.talk_lines().unwrap();
    assert_eq!((log.len(), log[0].1.as_str(), log[99].1.as_str()), (100, "5", "104"));
    assert_eq!(log[0].2.chars().count(), 400, "long replies are cut");
}

// ---- making things by voice ----

const HAT: &str = r#"{"kind":"clothes","rows":["0000000000000000","0000000000000000","0000000220000000","0000011111100000","0000111111110000","0001111111111000","0001111111111000","0001111111111000","0222222222222220","2222222222222222","0000000000000000","0000000000000000"]}"#;

fn shelf(s: &Server) -> Vec<petstick::maker::Thing> {
    petstick::maker::list(&s.app, s.app.homes().unwrap()[0].id).unwrap()
}

#[tokio::test]
async fn asked_to_make_a_thing_the_ai_draws_it_and_he_gets_it() {
    let (_s, mut ws, asked) = talk("Can you make me a red hat, please?", HAT, 10).await;
    assert_eq!(ctrl(&next(&mut ws).await), ("say".into(), 0, "drawing...".into()));
    let made = next(&mut ws).await;
    assert_eq!((made["type"].as_str(), made["k"].as_u64(), made["w"].as_u64(), made["h"].as_u64()), (Some("made"), Some(1), Some(16), Some(12)));
    assert!(made["px"].as_str().unwrap().contains("0222222222222220"), "the AI's pixels");
    assert_eq!(ctrl(&next(&mut ws).await), ("say".into(), 0, "a red hat!".into()));
    assert_eq!(shelf(&_s).len(), 1);
    assert_eq!((shelf(&_s)[0].name.as_str(), shelf(&_s)[0].kind.as_str()), ("red hat", "clothes"));
    assert!(asked.lock().unwrap()[0].contains("red hat"));
    assert_eq!(talked(&_s).last().unwrap().1, "\"a red hat!\" (made by AI)");
}

#[tokio::test]
async fn a_known_word_inside_a_wish_does_not_hijack_it() {
    let (s, mut ws, _) = talk("Make him a toy guitar.", HAT.replace("clothes", "toy").leak(), 10).await;
    next(&mut ws).await;
    assert_eq!(next(&mut ws).await["type"], "made");
    assert_eq!(shelf(&s)[0].name, "toy guitar");

    let (s, mut ws, asked) = talk("Make him dance.", "unused", 10).await;
    assert_eq!(ctrl(&next(&mut ws).await).2, "dance");
    assert_eq!((shelf(&s).len(), asked.lock().unwrap().len()), (0, 0));
}

#[tokio::test]
async fn without_the_ai_he_gets_simple_shapes_or_says_he_cannot() {
    for (heard, ai) in [("Draw me a blue ball.", "a lovely ball!"), ("Draw me a blue ball.", r#"{"kind":"toy","rows":["000"]}"#)] {
        let (s, mut ws, _) = talk(heard, ai, 10).await;
        next(&mut ws).await;
        let made = next(&mut ws).await;
        assert_eq!((made["type"].as_str(), made["k"].as_u64()), (Some("made"), Some(2)), "{ai}");
        assert!(made["px"].as_str().unwrap().contains('4'), "blue");
        assert_eq!(shelf(&s).len(), 1);
        assert_eq!(talked(&s).last().unwrap().1, "\"a blue ball!\" (made, simple shape)");
    }

    let (s, mut ws, asked) = talk("Make me a dragon.", HAT, 0).await;
    next(&mut ws).await;
    assert_eq!(ctrl(&next(&mut ws).await).2, "can't draw that");
    assert_eq!((shelf(&s).len(), asked.lock().unwrap().len()), (0, 0));
}
