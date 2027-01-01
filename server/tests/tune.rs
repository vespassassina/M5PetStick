mod common;
use common::*;
use serde_json::json;

async fn signed_in(s: &Server) -> (reqwest::Client, String) {
    let c = reqwest::Client::builder().redirect(reqwest::redirect::Policy::none()).build().unwrap();
    let r = c.post(s.url("/login")).form(&[("password", "correct horse")]).send().await.unwrap();
    let session = r.headers()["set-cookie"].to_str().unwrap().split(';').next().unwrap().to_string();
    (c, session)
}

#[tokio::test]
async fn a_tune_sent_from_the_page_reaches_the_stick_until_he_has_it() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    let (c, cookie) = signed_in(&s).await;
    let post = |form: &[(&str, &str)]| c.post(s.url("/h/pip/tune")).header("cookie", &cookie).form(form).send();

    // Pasted, with the line breaks a text box sends.
    let r = post(&[("tune", "mine:d=4,b=60:\r\nc,d,e\r\n")]).await.unwrap();
    assert_eq!(r.status(), 303);
    let m = next(&mut ws).await;
    assert_eq!((m["type"].as_str(), m["tune"].as_str()), (Some("tune"), Some("mine:d=4,b=60:c,d,e")));
    let page = c.get(s.url("/h/pip?tab=settings")).header("cookie", &cookie).send().await.unwrap().text().await.unwrap();
    assert!(page.contains("Waiting for him"));
    say(&mut ws, json!({ "type": "tuned" })).await;
    news(&mut ws, 7, "fed", "").await; // heard: nothing is left to send
    let page = c.get(s.url("/h/pip?tab=settings")).header("cookie", &cookie).send().await.unwrap().text().await.unwrap();
    assert!(!page.contains("Waiting for him"));

    // One from the pack.
    assert_eq!(post(&[("pick", "Neon Pip")]).await.unwrap().status(), 303);
    assert!(next(&mut ws).await["tune"].as_str().unwrap().starts_with("Neon Pip:"));
    say(&mut ws, json!({ "type": "tuned" })).await;

    // Forget it.
    assert_eq!(post(&[("forget", "1")]).await.unwrap().status(), 303);
    assert_eq!(next(&mut ws).await["tune"].as_str(), Some(""));
    say(&mut ws, json!({ "type": "tuned" })).await;

    // Not a ringtone: said so, nothing sent.
    for bad in [&[("tune", "hello")][..], &[("tune", "")], &[("pick", "nothing")]] {
        let r = post(bad).await.unwrap();
        assert_eq!(r.status(), 200);
        assert!(r.text().await.unwrap().contains("alert-danger"));
    }
    news(&mut ws, 8, "fed", "").await;

    // Nobody without the password.
    let r = c.post(s.url("/h/pip/tune")).form(&[("forget", "1")]).send().await.unwrap();
    assert!(r.headers()["location"].to_str().unwrap().starts_with("/login"));
}
