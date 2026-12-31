mod common;
use axum::{routing::post, Json, Router};
use common::*;
use petstick::director;
use serde_json::{json, Value};
use std::sync::{
    atomic::{AtomicUsize, Ordering},
    Arc,
};

async fn mock_ai(reply: Value) -> (String, Arc<AtomicUsize>) {
    let hits = Arc::new(AtomicUsize::new(0));
    let h = hits.clone();
    let app = Router::new().route(
        "/v1/messages",
        post(move || {
            let h = h.clone();
            let reply = reply.clone();
            async move {
                h.fetch_add(1, Ordering::SeqCst);
                Json(reply)
            }
        }),
    );
    let listener = tokio::net::TcpListener::bind("127.0.0.1:0").await.unwrap();
    let url = format!("http://{}/v1/messages", listener.local_addr().unwrap());
    tokio::spawn(async move { axum::serve(listener, app).await.unwrap() });
    (url, hits)
}

#[tokio::test]
async fn ai_off_makes_zero_calls_and_key_never_leaks() {
    // SV6 & SV10
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    let id = s.app.homes().unwrap()[0].id;
    let (url, hits) = mock_ai(json!({"content":[{"text":"{\"do\":\"dance\",\"emote\":3,\"say\":\"yay!\",\"sfx\":\"happy\"}"}],"usage":{"input_tokens":100,"output_tokens":20}})).await;

    // Default config is OFF -> 0 calls
    assert!(director::ask(&s.app, id, "petted").await.unwrap().is_none());
    assert_eq!(hits.load(Ordering::SeqCst), 0);

    // Save with key via System page; key must never be shown or leaked
    let c = reqwest::Client::builder().redirect(reqwest::redirect::Policy::none()).build().unwrap();
    let r = c.post(s.url("/login")).form(&[("password", "correct horse")]).send().await.unwrap();
    let session = r.headers()["set-cookie"].to_str().unwrap().split(';').next().unwrap().to_string();
    c.post(s.url("/system/brain"))
        .header("cookie", &session)
        .form(&[
            ("enabled", "1"),
            ("provider", "0"),
            ("endpoint", &url),
            ("model", "claude-haiku-4-5"),
            ("api_key", "sk-ant-TOPSECRET-KEY"),
            ("daily_limit_cents", "10"),
            ("global_limit_cents", "50"),
        ])
        .send()
        .await
        .unwrap();

    let page = c.get(s.url("/system/brain")).header("cookie", &session).send().await.unwrap().text().await.unwrap();
    assert!(!page.contains("TOPSECRET"), "API key must never appear on page");
    let full = c.get(s.url("/system/full-backup")).header("cookie", &session).send().await.unwrap().bytes().await.unwrap();
    assert!(!String::from_utf8_lossy(&full).contains("TOPSECRET"), "API key must never appear in backup");

    let got = director::ask(&s.app, id, "petted").await.unwrap().unwrap();
    assert_eq!(got.action, "dance");
    assert_eq!(got.say, "yay!");
    assert_eq!(hits.load(Ordering::SeqCst), 1);
}

#[tokio::test]
async fn daily_limit_stops_pet_a_without_stopping_pet_b_and_shows_on_page() {
    // SV8 & SV20
    let s = start().await;
    let t1 = s.pair().await;
    let mut ws1 = s.connect(&t1).await.unwrap();
    hello(&mut ws1, "pip").await;
    let t2 = s.pair().await;
    let mut ws2 = s.connect(&t2).await.unwrap();
    hello(&mut ws2, "momo").await;
    let homes = s.app.homes().unwrap();
    let (a, b) = (homes[0].id, homes[1].id);

    // Big token usage so 1 call hits a 1-cent per-pet limit, while global limit is 2 cents
    let (url, hits) = mock_ai(json!({
        "content": [{"text": "{\"do\":\"look\",\"emote\":2,\"say\":\"hello!\",\"sfx\":\"chat\"}"}],
        "usage": {"input_tokens": 50000, "output_tokens": 10000}
    }))
    .await;
    director::save(
        &s.app,
        &director::Config {
            enabled: true,
            provider: "anthropic".into(),
            endpoint: url,
            api_key: "sk-test".into(),
            model: "claude-haiku-4-5".into(),
            daily_limit_cents: 1,
            global_limit_cents: 2,
        },
    )
    .unwrap();

    // Pet A: first call succeeds and hits Pet A's 1-cent limit
    assert!(director::ask(&s.app, a, "fed").await.unwrap().is_some());
    assert!(director::ask(&s.app, a, "fed").await.unwrap().is_none(), "Pet A stopped at its limit");
    // Pet B still works!
    assert!(director::ask(&s.app, b, "fed").await.unwrap().is_some(), "Pet B not stopped by Pet A");
    // Now global limit (2 cents) is hit -> Pet B stops too
    assert!(director::ask(&s.app, b, "fed").await.unwrap().is_none(), "global limit stops all");
    assert_eq!(hits.load(Ordering::SeqCst), 2);

    // Page says "At daily limit" (SV8)
    let c = reqwest::Client::builder().redirect(reqwest::redirect::Policy::none()).build().unwrap();
    let r = c.post(s.url("/login")).form(&[("password", "correct horse")]).send().await.unwrap();
    let session = r.headers()["set-cookie"].to_str().unwrap().split(';').next().unwrap().to_string();
    let page = c.get(s.url("/system/brain")).header("cookie", &session).send().await.unwrap().text().await.unwrap();
    assert!(page.contains("At daily limit"), "page must show daily limit reached");
}

#[tokio::test]
async fn postcard_text_off_by_default_and_pushes_when_enabled() {
    // S5.6: off by default (0 calls); when enabled, pushes sanitized <=48 char caption to stick
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    let id = s.app.homes().unwrap()[0].id;

    let (url, hits) = mock_ai(json!({
        "content": [{"text": "Sunny view from Pisa tower!"}],
        "usage": {"input_tokens": 50, "output_tokens": 12}
    }))
    .await;

    assert!(director::postcard_text(&s.app, id, "Pisa").await.unwrap().is_none());
    assert_eq!(hits.load(Ordering::SeqCst), 0);

    director::save(
        &s.app,
        &director::Config {
            enabled: true,
            provider: "anthropic".into(),
            endpoint: url,
            api_key: "sk-test".into(),
            model: "claude-haiku-4-5".into(),
            daily_limit_cents: 10,
            global_limit_cents: 20,
        },
    )
    .unwrap();
    let got = director::postcard_text(&s.app, id, "Pisa").await.unwrap().unwrap();
    assert_eq!(got, "Sunny view from Pisa tower!");
    assert_eq!(hits.load(Ordering::SeqCst), 1);
}
