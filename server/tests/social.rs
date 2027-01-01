mod common;
use axum::{routing::post, Json, Router};
use common::*;
use petstick::social;
use serde_json::json;
use std::sync::{
    atomic::{AtomicUsize, Ordering},
    Arc,
};

async fn mock_ig() -> (String, Arc<AtomicUsize>) {
    let hits = Arc::new(AtomicUsize::new(0));
    let h1 = hits.clone();
    let h2 = hits.clone();
    let app = Router::new()
        .route(
            "/12345/media",
            post(move || {
                let h = h1.clone();
                async move {
                    h.fetch_add(1, Ordering::SeqCst);
                    Json(json!({"id": "c_1"}))
                }
            }),
        )
        .route(
            "/12345/media_publish",
            post(move || {
                let h = h2.clone();
                async move {
                    h.fetch_add(1, Ordering::SeqCst);
                    Json(json!({"id": "p_1"}))
                }
            }),
        );
    let listener = tokio::net::TcpListener::bind("127.0.0.1:0").await.unwrap();
    let url = format!("http://{}", listener.local_addr().unwrap());
    tokio::spawn(async move { axum::serve(listener, app).await.unwrap() });
    (url, hits)
}

#[test]
fn privacy_filter_strips_all_planted_secrets_across_100_posts() {
    // SV15: 100 posts with owner name, town, address, Wi-Fi, work, IPs, emails, Claude planted -> none in output
    let p = social::Privacy {
        owner_name: "Diego Rossi".into(),
        home_town: "Bologna".into(),
        address: "Via Roma 42".into(),
        wifi: "CasaDiego5G".into(),
        work: "ProjectPhoenix, Q4Budget, AcmeCorp".into(),
    };
    let planted = ["diego", "rossi", "bologna", "via roma 42", "casadiego5g", "projectphoenix", "q4budget", "acmecorp", "claude", "192.168.1.50", "secret@example.com"];
    for i in 0..100 {
        let raw = format!(
            "Day {i}: Diego Rossi walked in Bologna near Via Roma 42 at 08:30 on CasaDiego5G while Claude ran ProjectPhoenix for AcmeCorp (Q4Budget, 192.168.1.50, secret@example.com). I caught a fish!"
        );
        let out = social::sanitize(&raw, &p);
        let low = out.to_lowercase();
        for bad in planted {
            assert!(!low.contains(bad), "post {i} leaked '{bad}': {out}");
        }
        assert!(out.contains("the island"), "home town should become 'the island': {out}");
        assert!(out.contains("caught a fish"), "pet story should survive: {out}");
    }
}

#[tokio::test]
async fn posting_off_and_ask_me_never_post_without_yes_and_keys_never_leak() {
    // SV14 & SV10
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    let id = s.app.homes().unwrap()[0].id;
    let (ig_api, hits) = mock_ig().await;

    // Off by default: nothing created, nothing sent
    assert!(social::make_draft(&s.app, id, "instagram", "Trip", "Sunny day!", 1, false).unwrap().is_none());
    assert_eq!(hits.load(Ordering::SeqCst), 0);

    // Enable "ask" mode for Instagram and Reddit
    let mut cfg = social::load(&s.app).unwrap();
    let ps = cfg.pet_mut(id);
    ps.ig_mode = "ask".into();
    ps.ig_user_id = "12345".into();
    ps.ig_token = "IG-SUPERSECRET-TOKEN".into();
    ps.ig_api = ig_api;
    ps.reddit_mode = "ask".into();
    social::save(&s.app, &cfg).unwrap();

    // Draft created, but unapproved publish does NOTHING (SV14)
    let d = social::make_draft(&s.app, id, "instagram", "Alps", "Snowy peaks!", 1, false).unwrap().unwrap();
    assert!(!social::publish_instagram(&s.app, id, d.id, false).await.unwrap());
    assert_eq!(hits.load(Ordering::SeqCst), 0);

    // Approved publish sends to Instagram (media + publish = 2 HTTP hits)
    assert!(social::publish_instagram(&s.app, id, d.id, true).await.unwrap());
    assert_eq!(hits.load(Ordering::SeqCst), 2);

    // Reddit draft is queued for copy/paste, never auto-posted
    let rd = social::make_draft(&s.app, id, "reddit", "Question", "Does anyone else's human sleep nine hours?", 0, true).unwrap().unwrap();
    assert_eq!(rd.platform, "reddit");

    // SV10: token never shown under Sharing or in full backup
    let c = reqwest::Client::builder().redirect(reqwest::redirect::Policy::none()).build().unwrap();
    let r = c.post(s.url("/login")).form(&[("password", "correct horse")]).send().await.unwrap();
    let session = r.headers()["set-cookie"].to_str().unwrap().split(';').next().unwrap().to_string();
    let page = c.get(s.url("/h/pip?tab=sharing")).header("cookie", &session).send().await.unwrap().text().await.unwrap();
    assert!(!page.contains("SUPERSECRET"), "Instagram token must never appear on page");
    assert!(page.contains("Does anyone else"), "Reddit draft should appear under Sharing");
    let full = c.get(s.url("/system/full-backup")).header("cookie", &session).send().await.unwrap().bytes().await.unwrap();
    assert!(!String::from_utf8_lossy(&full).contains("SUPERSECRET"), "Instagram token must never appear in backup");
}
