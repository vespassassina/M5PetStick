mod common;
use common::{start, Server};
use std::time::Duration;
use tokio::net::UdpSocket;

/// A stick asking who is there, at a server that listens for it.
async fn stick(s: &Server) -> UdpSocket {
    let ear = UdpSocket::bind("127.0.0.1:0").await.unwrap();
    let at = ear.local_addr().unwrap();
    tokio::spawn(petstick::discover::listen(s.app.clone(), ear, 4321));
    let stick = UdpSocket::bind("127.0.0.1:0").await.unwrap();
    stick.connect(at).await.unwrap();
    stick
}

async fn ask(stick: &UdpSocket, what: &str) -> Option<String> {
    stick.send(what.as_bytes()).await.unwrap();
    let mut buf = [0u8; 64];
    let n = tokio::time::timeout(Duration::from_millis(400), stick.recv(&mut buf)).await.ok()?.unwrap();
    Some(String::from_utf8(buf[..n].to_vec()).unwrap())
}

#[tokio::test]
async fn a_stick_that_asks_gets_a_code_that_pairs() {
    let s = start().await;
    let stick = stick(&s).await;
    // nobody owns this server yet
    assert_eq!(ask(&stick, "petstick?1").await, None);
    s.app.set_password("correct horse").unwrap();
    // switched off in System
    s.app.set("find", Some("off")).unwrap();
    assert_eq!(ask(&stick, "petstick?1").await, None);
    s.app.set("find", None).unwrap();
    assert_eq!(ask(&stick, "hello?").await, None);

    let said = ask(&stick, "petstick?1").await.unwrap();
    let words: Vec<&str> = said.split(' ').collect();
    assert_eq!((words[0], words[1], words.len()), ("petstick!1", "4321", 3));
    assert!(s.app.homes().unwrap().is_empty(), "asking alone makes no home");
    assert!(s.pair_with(words[2]).await.is_some());
    assert_eq!(s.app.homes().unwrap().len(), 1);
    // one code, then a pause: a shouting stick cannot fill the table
    assert_eq!(ask(&stick, "petstick?1").await, None);
}

#[tokio::test]
async fn system_switches_finding_off_and_on() {
    let s = start().await;
    s.app.set_password("correct horse").unwrap();
    let c = reqwest::Client::builder().redirect(reqwest::redirect::Policy::none()).build().unwrap();
    let r = c.post(s.url("/login")).form(&[("password", "correct horse")]).send().await.unwrap();
    let session = r.headers()["set-cookie"].to_str().unwrap().split(';').next().unwrap().to_string();
    for (sent, on) in [("0", false), ("1", true)] {
        let page = c.post(s.url("/system/basics")).header("cookie", &session).form(&[("find", sent)]).send().await.unwrap();
        assert_eq!(page.status(), 200);
        assert_eq!(petstick::discover::finds(&s.app), on);
    }
}
