mod common;
use axum::{routing::post, Json, Router};
use common::*;
use petstick::director;
use serde_json::json;
use std::sync::{
    atomic::{AtomicUsize, Ordering},
    Arc,
};

async fn mock_ai(reply: serde_json::Value) -> (String, Arc<AtomicUsize>) {
    let hits = Arc::new(AtomicUsize::new(0));
    let h = hits.clone();
    let app = Router::new().route(
        "/v1/messages",
        post(move || {
            let hits = h.clone();
            let reply = reply.clone();
            async move {
                hits.fetch_add(1, Ordering::SeqCst);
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
async fn life_tab_renders_scrollable_lifeline_and_ai_summarize_and_add() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    let home = s.app.homes().unwrap()[0].clone();

    // Seed some milestones
    let db = s.app.home(home.id).unwrap();
    let now = petstick::now();
    db.add_news(now - 86400 * 3, 1, "hatched", "Pip hatched on the sunny island!", "", 0, "").unwrap();
    db.add_news(now - 86400 * 2, 2, "place", "Walked around Pisa tower!", "Pisa", 0, "").unwrap();
    db.add_news(now - 86400, 3, "party", "Big birthday party with friends!", "", 0, "").unwrap();

    // Public Life tab renders scrollable lifeline bar, range scrubber, and milestones
    let c = reqwest::Client::builder().redirect(reqwest::redirect::Policy::none()).build().unwrap();
    let page = c.get(s.url(&format!("/p/{}/life", home.slug))).send().await.unwrap().text().await.unwrap();
    assert!(page.contains("lifeline-bar"), "must have scrollable lifeline bar");
    assert!(page.contains("lifeline-range"), "must have range scrubber");
    assert!(page.contains("Pip hatched on the sunny island!"));
    assert!(page.contains("Walked around Pisa tower!"));
    assert!(page.contains("Brain Off"), "AI off by default");

    // Log in as admin to test AI summarize and AI add moment
    let r = c.post(s.url("/login")).form(&[("password", "correct horse")]).send().await.unwrap();
    let session = r.headers()["set-cookie"].to_str().unwrap().split(';').next().unwrap().to_string();

    // Enable mock Brain for summary
    let (sum_url, sum_hits) = mock_ai(json!({
        "content": [{"text": "Pip hatched on a sunny island, explored Pisa, and threw an unforgettable birthday party."}],
        "usage": {"input_tokens": 120, "output_tokens": 25}
    }))
    .await;
    director::save(
        &s.app,
        &director::Config {
            enabled: true,
            provider: "anthropic".into(),
            endpoint: sum_url,
            api_key: "sk-test".into(),
            model: "claude-haiku-4-5".into(),
            daily_limit_cents: 10,
            global_limit_cents: 20,
        },
    )
    .unwrap();

    let res = c
        .post(s.url(&format!("/p/{}/life/ai", home.slug)))
        .header("cookie", &session)
        .form(&[("do", "summarize")])
        .send()
        .await
        .unwrap()
        .text()
        .await
        .unwrap();
    assert!(res.contains("Pip hatched on a sunny island, explored Pisa"));
    assert_eq!(sum_hits.load(Ordering::SeqCst), 1);

    // Now test AI Add a moment
    let (add_url, add_hits) = mock_ai(json!({
        "content": [{"text": "{\"title\":\"Gelato in Pisa\",\"text\":\"Shared a giant lemon gelato right beside the leaning tower!\"}"}],
        "usage": {"input_tokens": 120, "output_tokens": 30}
    }))
    .await;
    director::save(
        &s.app,
        &director::Config {
            enabled: true,
            provider: "anthropic".into(),
            endpoint: add_url,
            api_key: "sk-test".into(),
            model: "claude-haiku-4-5".into(),
            daily_limit_cents: 10,
            global_limit_cents: 20,
        },
    )
    .unwrap();

    let res2 = c
        .post(s.url(&format!("/p/{}/life/ai", home.slug)))
        .header("cookie", &session)
        .form(&[("do", "add")])
        .send()
        .await
        .unwrap()
        .text()
        .await
        .unwrap();
    assert!(res2.contains("Gelato in Pisa"));
    assert!(res2.contains("Shared a giant lemon gelato"));
    assert_eq!(add_hits.load(Ordering::SeqCst), 1);

    // Pet's own published retro mini-website (`/p/{slug}/site`)
    let site = c.get(s.url(&format!("/p/{}/site", home.slug))).send().await.unwrap().text().await.unwrap();
    assert!(site.contains("Home Page!"));
    assert!(site.contains("Visitor #000001"));
    assert!(site.contains("<svg"));
}

#[tokio::test]
async fn life_tab_shows_the_hidden_bars_the_kpis_and_the_graphs() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    let home = s.app.homes().unwrap()[0].clone();
    let url = s.url(&format!("/p/{}/life", home.slug));
    let c = reqwest::Client::new();

    // An old stick says nothing about feelings: no bars, but the counts are there
    let page = c.get(&url).send().await.unwrap().text().await.unwrap();
    assert!(page.contains("Days on the Hub") && page.contains("What happened"));
    assert!(!page.contains("Loneliness"), "no numbers, no bars");

    let mut m = pet("pip");
    for (k, v) in [("hunger", 70), ("tired", 20), ("bored", 30), ("cuddle", 40), ("lonely", 63), ("bond", 27)] {
        m[k] = json!(v);
    }
    m["mood"] = json!("sad");
    say(&mut ws, m).await;
    let db = s.app.home(home.id).unwrap();
    for _ in 0..100 {
        if !db.stats(0, 0).unwrap().is_empty() {
            break;
        }
        tokio::time::sleep(std::time::Duration::from_millis(20)).await;
    }
    let seen = db.stats(0, 0).unwrap();
    assert_eq!((seen.len(), seen[0].v), (1, [70, 20, 30, 40, 63, 27]));

    // One row an hour, the last one wins; old rows go
    let now = petstick::now();
    let hour = now - now % 3600;
    let mut st = json!({"hunger": 1, "tired": 2, "bored": 3, "cuddle": 4, "lonely": 5, "bond": 600});
    db.keep_stats(7, now - 100 * 86400, &st).unwrap();
    db.keep_stats(7, hour - 7200, &st).unwrap();
    st["lonely"] = json!(9);
    db.keep_stats(7, hour - 7199, &st).unwrap();
    let seven = db.stats(7, 0).unwrap();
    assert_eq!((seven.len(), seven[0].v), (1, [1, 2, 3, 4, 9, 100]));

    let page = c.get(&url).send().await.unwrap().text().await.unwrap();
    for want in ["Loneliness", "Love for you", "63", "27", "Sad", "You and him", "What he needs", "<polyline", "Numbers"] {
        assert!(page.contains(want), "missing {want}");
    }
}
