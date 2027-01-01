mod common;
use common::*;
use petstick::social;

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
async fn reddit_drafts_only_when_on_and_instagram_is_gone() {
    // SV10
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    let id = s.app.homes().unwrap()[0].id;
    // Off by default: nothing created
    assert!(social::make_draft(&s.app, id, "reddit", "Trip", "Sunny day!", 1, false).unwrap().is_none());

    // A file from before Instagram went: its keys and drafts are dropped
    std::fs::write(
        s.app.dir().join("social.json"),
        format!(r#"{{"pets":[{{"home":{id},"ig_mode":"auto","ig_token":"IG-SUPERSECRET-TOKEN","reddit_mode":"ask"}}],"drafts":[{{"id":1,"home":{id},"platform":"instagram","text":"Snowy peaks!"}}],"next_id":1}}"#),
    )
    .unwrap();
    assert!(social::load(&s.app).unwrap().drafts.is_empty());
    assert!(social::make_draft(&s.app, id, "instagram", "Alps", "Snowy peaks!", 1, false).unwrap().is_none());

    // Reddit draft is queued for copy/paste, never auto-posted
    let rd = social::make_draft(&s.app, id, "reddit", "Question", "Does anyone else's human sleep nine hours?", 0, true).unwrap().unwrap();
    assert_eq!(rd.platform, "reddit");

    // SV10: nothing of Instagram under Sharing, and no token in the full backup
    let c = reqwest::Client::builder().redirect(reqwest::redirect::Policy::none()).build().unwrap();
    let r = c.post(s.url("/login")).form(&[("password", "correct horse")]).send().await.unwrap();
    let session = r.headers()["set-cookie"].to_str().unwrap().split(';').next().unwrap().to_string();
    let page = c.get(s.url("/h/pip?tab=sharing")).header("cookie", &session).send().await.unwrap().text().await.unwrap();
    assert!(!page.contains("SUPERSECRET") && !page.contains("Instagram"), "Instagram is gone");
    assert!(page.contains("Does anyone else"), "Reddit draft should appear under Sharing");
    let full = c.get(s.url("/system/full-backup")).header("cookie", &session).send().await.unwrap().bytes().await.unwrap();
    assert!(!String::from_utf8_lossy(&full).contains("SUPERSECRET"), "Instagram token must never appear in backup");
}
