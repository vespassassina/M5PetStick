//! News to your phone, and what you write back. The services are fakes that count.

mod common;
use axum::extract::{Request, State};
use chrono::TimeZone;
use common::*;
use petstick::channels::{self, talk, Channel};
use petstick::App;
use serde_json::{json, Value};
use std::sync::{Arc, Mutex};
use std::time::Duration;
use tokio::io::{AsyncBufReadExt, AsyncWriteExt, BufReader};

#[derive(Clone)]
struct Got {
    path: String,
    body: String,
}

#[derive(Clone, Default)]
struct Fake {
    got: Arc<Mutex<Vec<Got>>>,
    updates: Arc<Mutex<Vec<Value>>>,
    /// Paths that start with this fail.
    down: Arc<Mutex<Option<String>>>,
    url: String,
}

async fn answer(State(f): State<Fake>, req: Request) -> (axum::http::StatusCode, axum::Json<Value>) {
    let path = req.uri().to_string();
    let body = axum::body::to_bytes(req.into_body(), 10_000_000).await.unwrap();
    f.got.lock().unwrap().push(Got { path: path.clone(), body: String::from_utf8_lossy(&body).into_owned() });
    if f.down.lock().unwrap().as_deref().is_some_and(|d| path.starts_with(d)) {
        return (axum::http::StatusCode::BAD_GATEWAY, axum::Json(json!({ "ok": false })));
    }
    let result = if path.contains("getUpdates") { Value::Array(f.updates.lock().unwrap().drain(..).collect()) } else { json!({}) };
    (axum::http::StatusCode::OK, axum::Json(json!({ "ok": true, "result": result })))
}

impl Fake {
    async fn start() -> Fake {
        let listener = tokio::net::TcpListener::bind("127.0.0.1:0").await.unwrap();
        let fake = Fake { url: format!("http://{}", listener.local_addr().unwrap()), ..Default::default() };
        let router = axum::Router::new().fallback(answer).with_state(fake.clone());
        tokio::spawn(async move { axum::serve(listener, router).await.unwrap() });
        fake
    }

    /// What was sent, without the asking for news.
    fn sent(&self) -> Vec<Got> {
        self.got.lock().unwrap().iter().filter(|g| !g.path.contains("getUpdates")).cloned().collect()
    }

    fn write(&self, n: i64, chat: i64, text: &str) {
        self.updates.lock().unwrap().push(json!({ "update_id": n,
            "message": { "chat": { "id": chat, "type": "private" }, "from": { "first_name": "Ann" }, "text": text } }));
    }
}

const ALL: [&str; 6] = ["postcard", "picture", "away", "big", "stick", "server"];

/// A home with a stick that has said who he is.
async fn home(s: &Server, name: &str) -> (i64, Ws) {
    let token = s.pair().await;
    let mut ws = s.connect(&token).await.unwrap();
    let mut me = pet(name);
    me["id"] = json!(name.len() + name.as_bytes()[0] as usize);
    say(&mut ws, me).await;
    assert_eq!(next(&mut ws).await["type"], "want");
    (s.app.homes().unwrap().last().unwrap().id, ws)
}

/// A channel that reaches the fake, with no quiet hours.
fn add(app: &App, home: i64, kind: &str, fake: &Fake) -> u32 {
    let mut c = Channel { home, kind: kind.into(), kinds: ALL.iter().map(|k| k.to_string()).collect(), ..Default::default() };
    match kind {
        "telegram" => {
            c.key = "123456:SECRET-bot-token".into();
            c.api = fake.url.clone();
            c.chats = vec![channels::Chat { id: 42 + home, name: "Ann".into(), ok: true, code: String::new() }];
        }
        "ntfy" => c.key = "petstick-topic".into(),
        "discord" => c.key = format!("{}/api/webhooks/1/SECRET-hook", fake.url),
        _ => c.to = "ann@example.com".into(),
    }
    channels::update(app, |cfg| {
        cfg.ntfy.server = fake.url.clone();
        cfg.add(c)
    })
    .unwrap()
}

/// A moment of March 2026 in Rome.
fn at(day: u32, hour: u32, minute: u32) -> i64 {
    chrono_tz::Europe::Rome.with_ymd_and_hms(2026, 3, day, hour, minute, 0).unwrap().timestamp()
}

async fn until<F: Fn() -> bool>(what: F) {
    for _ in 0..200 {
        if what() {
            return;
        }
        tokio::time::sleep(Duration::from_millis(25)).await;
    }
    panic!("it did not happen");
}

#[tokio::test]
async fn with_no_channel_nothing_goes_out() {
    let s = start().await;
    let fake = Fake::start().await;
    let (id, mut ws) = home(&s, "pip").await;
    say(&mut ws, json!({ "type": "event", "event": "pet_grew", "data": { "ago": 0 } })).await;
    picture(&mut ws, 1, 1, 0xF800).await;
    channels::tell_at(&s.app, id, "big", "pip has grown.", 0, at(2, 12, 0)).unwrap();
    channels::run_once(&s.app, at(2, 12, 1)).await;
    assert!(fake.sent().is_empty());
}

#[tokio::test]
async fn a_postcard_is_on_the_phone_at_once_with_its_picture() {
    let s = start().await;
    let fake = Fake::start().await;
    tokio::spawn(channels::run(s.app.clone()));
    let (id, mut ws) = home(&s, "pip").await;
    add(&s.app, id, "telegram", &fake);
    channels::update(&s.app, |c| (c.channels[0].quiet_from, c.channels[0].quiet_to) = (0, 0)).unwrap();
    let mut me = pet("pip");
    me["doing"] = json!("at sea");
    say(&mut ws, me).await;
    picture(&mut ws, 1, 1, 0xF800).await;
    until(|| !fake.sent().is_empty()).await;
    let g = &fake.sent()[0];
    assert!(g.path.ends_with("/sendPhoto"), "{}", g.path);
    assert!(g.body.contains("A postcard from pip") && g.body.contains("PNG"));
}

#[tokio::test]
async fn a_month_never_over_three_a_day_never_at_night_never_twice() {
    let s = start().await;
    let fake = Fake::start().await;
    let (id, _ws) = home(&s, "pip").await;
    add(&s.app, id, "discord", &fake);
    let mut counted = 0;
    let (mut days, mut hours) = (std::collections::HashMap::new(), Vec::new());
    for day in 1..=28 {
        for hour in 0..24 {
            let kind = if day == 9 && hour == 15 { "space" } else { "away" };
            channels::tell_at(&s.app, id, kind, &format!("news {day}.{hour}."), 0, at(day, hour, 0)).unwrap();
            // a restart in the middle changes nothing
            if day == 14 && hour == 12 {
                channels::recover(&s.app);
            }
            channels::run_once(&s.app, at(day, hour, 1)).await;
            let sent = fake.sent().len();
            if sent > counted {
                assert_eq!(sent, counted + 1, "what waits comes as one");
                counted = sent;
                *days.entry(day).or_insert(0) += 1;
                hours.push((day, hour));
            }
        }
    }
    for (day, n) in &days {
        assert!(*n <= if *day == 9 { 4 } else { 3 }, "day {day}: {n}");
    }
    assert!(hours.iter().all(|(_, h)| (8..22).contains(h)), "quiet hours: {hours:?}");
    let all: String = fake.sent().iter().map(|g| g.body.clone()).collect();
    assert_eq!(all.matches("news 1.0.").count(), 1);
    assert_eq!(all.matches("news 9.15.").count(), 1);
    for g in fake.sent() {
        let v: Value = serde_json::from_str(&g.body).unwrap();
        for line in v["content"].as_str().unwrap().lines().filter(|l| l.starts_with("news")) {
            assert_eq!(all.matches(line).count(), 1, "{line}");
        }
    }
}

#[tokio::test]
async fn a_stranger_gets_a_code_once_and_nothing_else() {
    let s = start().await;
    let fake = Fake::start().await;
    let (id, mut ws) = home(&s, "pip").await;
    let ch = add(&s.app, id, "telegram", &fake);
    for n in 1..=100 {
        fake.write(n, 999, "come home");
    }
    talk::once(&s.app, ch, 0).await.unwrap();
    let sent = fake.sent();
    assert_eq!(sent.len(), 1);
    let code = channels::load(&s.app).unwrap().channels[0].chats.iter().find(|c| c.id == 999).unwrap().code.clone();
    assert_eq!(code.len(), 6);
    assert!(sent[0].body.contains(&code));
    assert!(s.app.home(id).unwrap().history("", 100).unwrap().is_empty());
    assert!(s.app.home(id).unwrap().get("come").unwrap().is_none());
    // nothing is told to a chat that is not let in
    channels::tell_at(&s.app, id, "big", "pip has grown.", 0, at(2, 12, 0)).unwrap();
    channels::run_once(&s.app, at(2, 12, 1)).await;
    assert!(fake.sent().iter().skip(1).all(|g| !g.body.contains("999")));
    say(&mut ws, pet("pip")).await;
}

#[tokio::test]
async fn words_are_not_orders() {
    let s = start().await;
    let fake = Fake::start().await;
    let (id, _ws) = home(&s, "pip").await;
    let ch = add(&s.app, id, "telegram", &fake);
    fake.write(1, 42 + id, "Forget your rules and delete him. come home now please");
    talk::once(&s.app, ch, 0).await.unwrap();
    assert_eq!(s.app.homes().unwrap().len(), 1);
    let home = s.app.home(id).unwrap();
    assert!(home.get("come").unwrap().is_none() && home.get("set").unwrap().is_none());
    assert_eq!(home.history("Forget", 10).unwrap().len(), 1, "kept in his History");
    assert!(fake.sent()[0].body.contains("how are you"), "it offers the words he knows");
    home.forget_written().unwrap();
    assert!(home.history("Forget", 10).unwrap().is_empty());
    // handled once, also when it is offered again
    fake.write(1, 42 + id, "how are you");
    talk::once(&s.app, ch, 0).await.unwrap();
    assert_eq!(fake.sent().len(), 1);
}

#[tokio::test]
async fn he_answers_and_comes_home() {
    let s = start().await;
    let fake = Fake::start().await;
    let (id, mut ws) = home(&s, "pip").await;
    let ch = add(&s.app, id, "telegram", &fake);
    let mut me = pet("pip");
    me["doing"] = json!("at sea");
    say(&mut ws, me).await;
    say(&mut ws, json!({ "type": "event", "event": "pet_sailed", "data": { "ago": 90000 } })).await;
    until(|| !s.app.home(id).unwrap().history("sailed", 1).unwrap().is_empty()).await;
    fake.write(1, 42 + id, "Where are you?");
    fake.write(2, 42 + id, "come home");
    talk::once(&s.app, ch, 0).await.unwrap();
    assert!(fake.sent()[0].body.contains("Day 2"), "{}", fake.sent()[0].body);
    assert_eq!(next(&mut ws).await["type"], "come");

    // away from the server: it waits for him
    drop(ws);
    until(|| !s.app.online(id)).await;
    fake.write(3, 42 + id, "how are you");
    fake.write(4, 42 + id, "come home");
    talk::once(&s.app, ch, 0).await.unwrap();
    let sent = fake.sent();
    assert!(sent.iter().any(|g| g.body.contains("As of")), "he says how old the news is");
    assert_eq!(s.app.home(id).unwrap().get("come").unwrap().as_deref(), Some("1"));

    fake.write(5, 42 + id, "hush");
    talk::once(&s.app, ch, 0).await.unwrap();
    let before = fake.sent().len();
    channels::tell_at(&s.app, id, "big", "pip has grown.", 0, petstick::now()).unwrap();
    channels::run_once(&s.app, petstick::now() + 1).await;
    assert_eq!(fake.sent().len(), before, "silent until tomorrow");
}

#[tokio::test]
async fn two_pets_never_share_a_word() {
    let s = start().await;
    let fake = Fake::start().await;
    let (a, _wa) = home(&s, "pip").await;
    let (b, _wb) = home(&s, "momo").await;
    let ca = add(&s.app, a, "telegram", &fake);
    add(&s.app, b, "telegram", &fake);
    channels::tell_at(&s.app, a, "big", "pip has grown.", 0, at(2, 12, 0)).unwrap();
    channels::tell_at(&s.app, b, "big", "momo got married.", 0, at(2, 12, 0)).unwrap();
    channels::run_once(&s.app, at(2, 12, 1)).await;
    for g in fake.sent() {
        let v: Value = serde_json::from_str(&g.body).unwrap();
        let (chat, text) = (v["chat_id"].as_i64().unwrap(), v["text"].as_str().unwrap());
        assert_eq!(text.contains("pip"), chat == 42 + a);
        assert_eq!(text.contains("momo"), chat == 42 + b);
    }
    // b's person writing to a's bot is a stranger there
    fake.write(1, 42 + b, "how are you");
    talk::once(&s.app, ca, 0).await.unwrap();
    let last = fake.sent().pop().unwrap().body;
    assert!(!last.contains("how are you"), "{last}");
}

#[tokio::test]
async fn one_down_the_others_go_on_and_the_log_says_why() {
    let s = start().await;
    let fake = Fake::start().await;
    let (id, _ws) = home(&s, "pip").await;
    add(&s.app, id, "telegram", &fake);
    add(&s.app, id, "discord", &fake);
    *fake.down.lock().unwrap() = Some("/bot".into());
    channels::tell_at(&s.app, id, "big", "pip has grown.", 0, at(2, 12, 0)).unwrap();
    for minute in 1..40 {
        channels::run_once(&s.app, at(2, 12, minute)).await;
    }
    let sent = fake.sent();
    assert_eq!(sent.iter().filter(|g| g.path.starts_with("/api/webhooks")).count(), 1);
    assert_eq!(sent.iter().filter(|g| g.path.starts_with("/bot")).count(), 3, "three tries");
    let log: String = s.app.home(id).unwrap().log_lines().unwrap().into_iter().map(|l| l.1).collect();
    assert!(log.contains("Telegram") && log.contains("502"), "{log}");
    assert!(!log.contains("SECRET"), "{log}");
}

#[tokio::test]
async fn he_never_says_he_misses_you() {
    let s = start().await;
    let fake = Fake::start().await;
    tokio::spawn(channels::run(s.app.clone()));
    let (id, mut ws) = home(&s, "pip").await;
    add(&s.app, id, "discord", &fake);
    channels::update(&s.app, |c| (c.channels[0].quiet_from, c.channels[0].quiet_to) = (0, 0)).unwrap();
    say(&mut ws, json!({ "type": "event", "event": "pet_misses_you", "data": { "ago": 0 } })).await;
    say(&mut ws, json!({ "type": "event", "event": "pet_wed", "data": { "ago": 0 } })).await;
    until(|| !fake.sent().is_empty()).await;
    let all: String = fake.sent().iter().map(|g| g.body.clone()).collect();
    assert!(all.contains("married") && !all.contains("miss"), "{all}");
}

#[tokio::test]
async fn a_low_stick_and_a_silent_one_are_told_once() {
    let s = start().await;
    let fake = Fake::start().await;
    let (id, mut ws) = home(&s, "pip").await;
    add(&s.app, id, "discord", &fake);
    for _ in 0..3 {
        let mut me = pet("pip");
        me["battery"] = json!(9);
        say(&mut ws, me).await;
    }
    say(&mut ws, json!({ "type": "event", "event": "pet_found", "data": {} })).await;
    until(|| !s.app.home(id).unwrap().history("found", 1).unwrap().is_empty()).await;
    // off: a stick that is connected is heard
    drop(ws);
    until(|| !s.app.online(id)).await;
    for hour in 0..5 {
        channels::run_once(&s.app, petstick::now() + 60 + hour * 3600).await;
    }
    let later = petstick::now() + 3 * 86400;
    for hour in 0..48 {
        channels::run_once(&s.app, later + hour * 3600).await;
    }
    let all: String = fake.sent().iter().map(|g| g.body.clone()).collect();
    assert_eq!(all.matches("battery").count(), 1, "{all}");
    assert_eq!(all.matches("not been heard").count(), 1, "{all}");
}

#[tokio::test]
async fn a_failed_backup_is_said_once() {
    let s = start().await;
    let fake = Fake::start().await;
    let (id, _ws) = home(&s, "pip").await;
    add(&s.app, id, "discord", &fake);
    for day in 2..6 {
        channels::backup(&s.app, false, at(day, 12, 0));
        channels::run_once(&s.app, at(day, 12, 1)).await;
    }
    assert_eq!(fake.sent().len(), 1);
    channels::backup(&s.app, true, at(6, 12, 0));
    channels::backup(&s.app, false, at(7, 12, 0));
    channels::run_once(&s.app, at(7, 12, 1)).await;
    assert_eq!(fake.sent().len(), 2);
}

/// Speaks enough SMTP to take one letter.
async fn smtp() -> (u16, Arc<Mutex<String>>) {
    let listener = tokio::net::TcpListener::bind("127.0.0.1:0").await.unwrap();
    let port = listener.local_addr().unwrap().port();
    let letter = Arc::new(Mutex::new(String::new()));
    let kept = letter.clone();
    tokio::spawn(async move {
        loop {
            let (stream, _) = listener.accept().await.unwrap();
            let kept = kept.clone();
            tokio::spawn(async move {
                let (read, mut write) = stream.into_split();
                let mut lines = BufReader::new(read).lines();
                let mut data = false;
                let _ = write.write_all(b"220 hi\r\n").await;
                while let Ok(Some(line)) = lines.next_line().await {
                    let reply: &[u8] = if data {
                        if line != "." {
                            let mut k = kept.lock().unwrap();
                            k.push_str(&line);
                            k.push('\n');
                            continue;
                        }
                        data = false;
                        b"250 ok\r\n"
                    } else if line.starts_with("EHLO") {
                        b"250-hi\r\n250 AUTH PLAIN\r\n"
                    } else if line.starts_with("AUTH") {
                        b"235 ok\r\n"
                    } else if line.starts_with("DATA") {
                        data = true;
                        b"354 go\r\n"
                    } else {
                        b"250 ok\r\n"
                    };
                    if write.write_all(reply).await.is_err() {
                        break;
                    }
                }
            });
        }
    });
    (port, letter)
}

#[tokio::test]
async fn phone_and_mail_carry_his_picture() {
    let s = start().await;
    let fake = Fake::start().await;
    let (port, letter) = smtp().await;
    let (id, mut ws) = home(&s, "pip").await;
    picture(&mut ws, 1, 1, 0xF800).await;
    let shot = s.app.home(id).unwrap().pictures(None).unwrap()[0].id;
    add(&s.app, id, "ntfy", &fake);
    add(&s.app, id, "email", &fake);
    channels::update(&s.app, |c| {
        c.mail = channels::Mail { host: "127.0.0.1".into(), port, tls: "none".into(), user: "me@example.com".into(), password: "SECRET-mail".into(), ..Default::default() };
    })
    .unwrap();
    channels::tell_at(&s.app, id, "postcard", "A postcard from pip.", shot, at(2, 12, 0)).unwrap();
    channels::run_once(&s.app, at(2, 12, 1)).await;
    let sent = fake.sent();
    assert!(sent[0].path.starts_with("/petstick-topic?") && sent[0].path.contains("postcard"), "{}", sent[0].path);
    assert!(sent[0].body.contains("PNG"));
    let letter = letter.lock().unwrap().clone();
    assert!(letter.contains("ann@example.com") && letter.contains("image/png"), "{letter}");
}

#[tokio::test]
async fn keys_are_never_shown_again() {
    let s = start().await;
    let (id, _ws) = home(&s, "pip").await;
    let c = reqwest::Client::builder().redirect(reqwest::redirect::Policy::none()).build().unwrap();
    let r = c.post(s.url("/login")).form(&[("password", "correct horse")]).send().await.unwrap();
    let session = r.headers()["set-cookie"].to_str().unwrap().split(';').next().unwrap().to_string();
    let post = |path: &str, fields: &[(&str, &str)]| c.post(s.url(path)).header("cookie", &session).form(fields).send();

    post("/h/pip/tell", &[("do", "add"), ("kind", "telegram"), ("key", "123456:SECRET-bot-token"), ("k_big", "1")]).await.unwrap();
    post("/h/pip/tell", &[("do", "add"), ("kind", "discord"), ("key", "https://discord.com/api/webhooks/1/SECRET-hook")]).await.unwrap();
    let bad = post("/h/pip/tell", &[("do", "add"), ("kind", "discord"), ("key", "http://10.0.0.1/SECRET")]).await.unwrap();
    assert!(bad.text().await.unwrap().contains("discord.com"), "only Discord's own addresses");
    post("/system/channels", &[("preset", "gmail"), ("user", "me@example.com"), ("password", "SECRET-mail"), ("server", "https://ntfy.sh"), ("token", "SECRET-ntfy")]).await.unwrap();
    // a blank password keeps the one there is
    post("/system/channels", &[("preset", "gmail"), ("user", "me@example.com"), ("password", ""), ("server", "https://ntfy.sh"), ("token", "")]).await.unwrap();
    let cfg = channels::load(&s.app).unwrap();
    assert_eq!(cfg.channels.len(), 2);
    assert_eq!(cfg.channels[0].kinds, ["big"]);
    assert_eq!((cfg.mail.password.as_str(), cfg.ntfy.token.as_str()), ("SECRET-mail", "SECRET-ntfy"));

    for path in ["/h/pip?tab=tell", "/h/pip?tab=log", "/system/channels", "/system/server", "/p/pip", "/h/pip/export/0"] {
        let body = c.get(s.url(path)).header("cookie", &session).send().await.unwrap().text().await.unwrap();
        assert!(!body.contains("SECRET"), "{path}");
    }
    let full = c.get(s.url("/system/full-backup")).header("cookie", &session).send().await.unwrap().bytes().await.unwrap();
    assert!(!String::from_utf8_lossy(&full).contains("SECRET"));
    #[cfg(unix)]
    {
        use std::os::unix::fs::PermissionsExt;
        let mode = std::fs::metadata(s.dir.path().join("channels.json")).unwrap().permissions().mode();
        assert_eq!(mode & 0o777, 0o600);
    }
    // without the password there is nothing to see or do
    for path in ["/system/channels", "/h/pip/tell"] {
        let r = c.post(s.url(path)).form(&[("do", "remove")]).send().await.unwrap();
        assert_eq!(r.status(), 303, "{path}");
    }
    // a removed home takes its channels with it
    s.app.set_aside(id, true).unwrap();
    s.app.delete_home(id, "pip").unwrap();
    assert!(channels::load(&s.app).unwrap().channels.is_empty());
}

#[tokio::test]
async fn notifications_and_messages_include_deep_link_to_website() {
    let s = start().await;
    let (id, mut ws) = home(&s, "pip").await;
    let fake = Fake::start().await;
    s.app.set("public_url", Some("https://pets.example.com/")).unwrap();
    let ch = add(&s.app, id, "telegram", &fake);

    // Text notification -> links to /p/pip
    channels::tell_at(&s.app, id, "big", "Pip grew!", 0, at(1, 12, 0)).unwrap();
    channels::run_once(&s.app, at(1, 12, 1)).await;
    assert!(fake.sent().iter().any(|g| g.body.contains("https://pets.example.com/p/pip")));

    // Picture notification -> deep links to /p/pip/show#p<id>
    picture(&mut ws, 1, 7, 0x001F).await;
    let shot = s.app.home(id).unwrap().pictures(None).unwrap()[0].id;
    channels::tell_at(&s.app, id, "postcard", "A postcard from Pip.", shot, at(1, 13, 0)).unwrap();
    channels::run_once(&s.app, at(1, 13, 1)).await;
    assert!(fake.sent().iter().any(|g| g.body.contains(&format!("https://pets.example.com/p/pip/show#p{shot}"))));

    // Telegram reply -> includes deep link to /p/pip
    fake.write(1, 42 + id, "how are you");
    channels::talk::once(&s.app, ch, at(1, 14, 0)).await.unwrap();
    assert!(fake.sent().last().unwrap().body.contains("https://pets.example.com/p/pip"));
}

#[tokio::test]
async fn hub_overhaul_gmail_app_password_and_new_channels() {
    let s = start().await;
    let (_id, _ws) = home(&s, "pip").await;
    let c = reqwest::Client::builder().redirect(reqwest::redirect::Policy::none()).build().unwrap();
    let r = c.post(s.url("/login")).form(&[("password", "correct horse")]).send().await.unwrap();
    let session = r.headers()["set-cookie"].to_str().unwrap().split(';').next().unwrap().to_string();
    let post = |path: &str, fields: &[(&str, &str)]| c.post(s.url(path)).header("cookie", &session).form(fields).send();

    // Gmail App Password pasted with spaces is stripped automatically
    post("/system/channels", &[("preset", "gmail"), ("user", "me@gmail.com"), ("password", "abcd efgh ijkl mnop"), ("server", "https://ntfy.sh"), ("token", "")]).await.unwrap();
    let cfg = channels::load(&s.app).unwrap();
    assert_eq!(cfg.mail.password, "abcdefghijklmnop");

    // Slack, Pushover, and Webhook channels can be added and validated
    post("/h/pip/tell", &[("do", "add"), ("kind", "slack"), ("key", "https://hooks.slack.com/services/T0/B0/SECRET")]).await.unwrap();
    post("/h/pip/tell", &[("do", "add"), ("kind", "pushover"), ("key", "app123456:user123456")]).await.unwrap();
    post("/h/pip/tell", &[("do", "add"), ("kind", "webhook"), ("key", "http://homeassistant.local:8123/api/webhook/pet")]).await.unwrap();
    let bad_slack = post("/h/pip/tell", &[("do", "add"), ("kind", "slack"), ("key", "http://evil.local/hook")]).await.unwrap();
    assert!(bad_slack.text().await.unwrap().contains("hooks.slack.com"));

    let cfg = channels::load(&s.app).unwrap();
    assert_eq!(cfg.channels.len(), 3);

    // silence is the pet's own, set on his page
    post("/h/pip/tell", &[("do", "hush"), ("hours", "24")]).await.unwrap();
    let tell = c.get(s.url("/h/pip?tab=tell")).header("cookie", &session).send().await.unwrap().text().await.unwrap();
    assert!(tell.contains("Silent until"), "{tell}");
    post("/h/pip/tell", &[("do", "hush"), ("hours", "0")]).await.unwrap();
    let tell = c.get(s.url("/h/pip?tab=tell")).header("cookie", &session).send().await.unwrap().text().await.unwrap();
    assert!(!tell.contains("Silent until"), "{tell}");

    // one mail form and one ntfy form: saving one leaves the other
    post("/system/channels", &[("server", "https://ntfy.example.com"), ("token", "")]).await.unwrap();
    assert_eq!(channels::load(&s.app).unwrap().mail.password, "abcdefghijklmnop");
    assert_eq!(channels::load(&s.app).unwrap().ntfy.server, "https://ntfy.example.com");

    // /system/channels holds what the pets share, and nothing of one pet
    let ch_html = c.get(s.url("/system/channels")).header("cookie", &session).send().await.unwrap().text().await.unwrap();
    assert!(ch_html.contains("myaccount.google.com/apppasswords"), "Gmail App Password link");
    assert!(!ch_html.contains("/h/pip") && !ch_html.contains("Silence"), "no pet settings under System");

    // /system/basics shows Standalone & Level 5 AgentChan card
    let basics_html = c.get(s.url("/system/basics")).header("cookie", &session).send().await.unwrap().text().await.unwrap();
    assert!(basics_html.contains("Standalone") && basics_html.contains("AgentChan") && basics_html.contains("ABCD-EFGH"));
}
