mod common;
use common::*;
use serde_json::json;

#[tokio::test]
async fn a_stick_pairs_with_a_code_once() {
    let s = start().await;
    let code = s.app.new_code(None).unwrap();
    assert_eq!(code.len(), 9, "ABCD-EFGH");
    let token = s.pair_with(&code).await.unwrap();
    assert!(token.len() >= 16 && token.len() < 68 && token.chars().all(|c| c.is_ascii_alphanumeric()));
    assert!(s.pair_with(&code).await.is_none(), "a code works once");
    assert!(s.connect(&token).await.is_some());
    assert!(s.connect("0123456789abcdef0123").await.is_none(), "a made-up pass is refused");
}

#[tokio::test]
async fn guessing_codes_is_slowed_down() {
    let s = start().await;
    for _ in 0..10 {
        assert!(s.pair_with("AAAA-AAAA").await.is_none());
    }
    let code = s.app.new_code(None).unwrap();
    assert!(s.pair_with(&code).await.is_none(), "locked for a minute");
}

#[tokio::test]
async fn each_home_keeps_only_its_own() {
    let s = start().await;
    let words = ["apricot", "bramble", "cinnamon"];
    for (i, w) in words.iter().enumerate() {
        let t = s.pair().await;
        let mut ws = s.connect(&t).await.unwrap();
        hello(&mut ws, w).await;
        news(&mut ws, 1, "fed", &format!("yum {w}")).await;
        picture(&mut ws, 1, 100 + i as u32, 0xF800).await;
    }
    let homes = s.app.homes().unwrap();
    assert_eq!(homes.len(), 3);
    for (i, h) in homes.iter().enumerate() {
        assert_eq!(h.slug, words[i]);
        let page = reqwest::get(s.url(&format!("/p/{}", h.slug))).await.unwrap().text().await.unwrap();
        for (j, w) in words.iter().enumerate() {
            assert_eq!(page.contains(w), i == j, "{w} on the page of {}", h.slug);
        }
        let home = s.app.home(h.id).unwrap();
        assert_eq!(home.pictures(None).unwrap().len(), 1);
        assert_eq!(home.history("", 100).unwrap().len(), 1);
    }
}

#[tokio::test]
async fn one_broken_home_leaves_the_others_alone() {
    let s = start().await;
    for name in ["alpha", "beta"] {
        let t = s.pair().await;
        let mut ws = s.connect(&t).await.unwrap();
        hello(&mut ws, name).await;
        news(&mut ws, 1, "fed", name).await;
    }
    let a = s.app.homes().unwrap()[0].id;
    let db = s.dir.path().join(format!("homes/{a}/home.db"));
    for f in ["home.db-wal", "home.db-shm"] {
        let _ = std::fs::remove_file(db.with_file_name(f));
    }
    std::fs::write(&db, b"this is not a database, it is rubbish of some length ....................").unwrap();
    let hub = reqwest::get(s.url("/")).await.unwrap();
    assert!(hub.status().is_success());
    let hub = hub.text().await.unwrap();
    assert!(hub.contains("beta") && hub.contains("alpha"));
    assert!(hub.contains("data-broken"), "the Hub says what is wrong with alpha");
    assert!(reqwest::get(s.url("/p/beta")).await.unwrap().status().is_success());
}

#[tokio::test]
async fn news_sent_twice_is_kept_once() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    for _ in 0..2 {
        say(&mut ws, json!({ "type": "news", "n": 7, "what": "played", "at": 1_800_000_000 })).await;
        assert_eq!(next(&mut ws).await["n"], 7);
    }
    let home = s.app.home(s.app.homes().unwrap()[0].id).unwrap();
    assert_eq!(home.history("", 100).unwrap().len(), 1);
}

#[tokio::test]
async fn a_picture_is_on_the_page_in_its_own_colours() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    picture(&mut ws, 3, 42, 0x001F).await; // blue
    picture(&mut ws, 3, 42, 0x001F).await; // again: the server has it
    let page = reqwest::get(s.url("/p/pip")).await.unwrap().text().await.unwrap();
    let at = page.find("/p/pip/pic/").expect("a picture on the page");
    let path: String = page[at..].chars().take_while(|c| *c != '"').collect();
    let bytes = reqwest::get(s.url(&path)).await.unwrap().bytes().await.unwrap();
    let mut reader = png::Decoder::new(std::io::Cursor::new(bytes.to_vec())).read_info().unwrap();
    let mut buf = vec![0; reader.output_buffer_size().unwrap()];
    reader.next_frame(&mut buf).unwrap();
    assert_eq!(&buf[..3], &[0, 0, 255]);
    assert_eq!(buf.len(), 240 * 135 * 3);

    // Hidden by the owner: off the page, and its address answers nobody else.
    let home = s.app.home(s.app.homes().unwrap()[0].id).unwrap();
    home.hide_picture(home.pictures(None).unwrap()[0].id, true).unwrap();
    assert_eq!(reqwest::get(s.url(&path)).await.unwrap().status(), 404);
}

#[tokio::test]
async fn a_setting_changed_on_the_page_reaches_the_stick_unless_the_stick_is_newer() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    let id = s.app.homes().unwrap()[0].id;
    s.app.change_setting(id, json!({ "bright": 1 })).unwrap();
    let m = next(&mut ws).await;
    assert_eq!((m["type"].as_str(), m["bright"].as_i64()), (Some("set"), Some(1)));
    say(&mut ws, json!({ "type": "was_set" })).await;

    drop(ws);
    tokio::time::sleep(std::time::Duration::from_millis(100)).await;
    s.app.change_setting(id, json!({ "bright": 3 })).unwrap();
    let mut ws = s.connect(&t).await.unwrap();
    let mut p = pet("pip");
    p["cfg_age"] = json!(0); // changed on the stick just now, after the page
    tokio::time::sleep(std::time::Duration::from_millis(1100)).await;
    say(&mut ws, p).await;
    news(&mut ws, 9, "fed", "").await; // nothing else came first: the change was dropped
}

#[tokio::test]
async fn a_save_put_back_saves_what_was_there_first() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    let id = s.app.homes().unwrap()[0].id;
    let first = loop {
        if let Some(x) = s.app.home(id).unwrap().saves().unwrap().first() {
            break x.id;
        }
        tokio::time::sleep(std::time::Duration::from_millis(20)).await;
    };
    s.app.restore(id, first).unwrap();
    assert_eq!(next(&mut ws).await, json!({ "type": "want", "save": 1 }));
    say(&mut ws, json!({ "type": "save", "data": "cd".repeat(136) })).await;
    let load = next(&mut ws).await;
    assert_eq!((load["type"].as_str(), load["data"].as_str()), (Some("load"), Some("ab".repeat(136).as_str())));
    say(&mut ws, json!({ "type": "loaded", "ok": true })).await;
    news(&mut ws, 1, "woke", "").await;
    let saves = s.app.home(id).unwrap().saves().unwrap();
    assert_eq!(saves.len(), 2);
    assert_eq!(saves[0].why, "before restore");
}

#[tokio::test]
async fn a_new_stick_takes_over_a_home_and_the_old_pass_ends() {
    let s = start().await;
    let old = s.pair().await;
    let mut ws = s.connect(&old).await.unwrap();
    hello(&mut ws, "pip").await;
    let id = s.app.homes().unwrap()[0].id;
    let new = s.pair_with(&s.app.new_code(Some(id)).unwrap()).await.unwrap();
    assert!(s.connect(&old).await.is_none());
    assert!(s.connect(&new).await.is_some());
    assert_eq!(s.app.homes().unwrap().len(), 1);
}

#[tokio::test]
async fn a_home_put_aside_comes_back_the_same() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    picture(&mut ws, 1, 5, 0x07E0).await;
    let id = s.app.homes().unwrap()[0].id;
    let before = reqwest::get(s.url("/p/pip")).await.unwrap().text().await.unwrap();
    s.app.set_aside(id, true).unwrap();
    assert_eq!(reqwest::get(s.url("/p/pip")).await.unwrap().status(), 404);
    assert!(!reqwest::get(s.url("/")).await.unwrap().text().await.unwrap().contains("/p/pip"));
    assert!(s.app.delete_home(id, "wrong").is_err());
    s.app.set_aside(id, false).unwrap();
    let after = reqwest::get(s.url("/p/pip")).await.unwrap().text().await.unwrap();
    assert_eq!(before.matches("/pic/").count(), after.matches("/pic/").count());
}

#[tokio::test]
async fn the_oldest_of_a_full_list_of_saves_can_be_put_back() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    news(&mut ws, 1, "woke", "").await;
    let id = s.app.homes().unwrap()[0].id;
    let home = s.app.home(id).unwrap();
    let oldest = home.saves().unwrap().last().unwrap().id;
    for _ in 0..29 {
        home.add_save("2026-01-01", &"ef".repeat(144), "night").unwrap();
    }
    assert_eq!(home.saves().unwrap().len(), 30);
    s.app.restore(id, oldest).unwrap();
    assert_eq!(next(&mut ws).await["type"], "want");
    say(&mut ws, json!({ "type": "save", "data": "cd".repeat(144) })).await;
    let load = next(&mut ws).await;
    assert_eq!((load["type"].as_str(), load["data"].as_str()), (Some("load"), Some("ab".repeat(136).as_str())));
}

#[tokio::test]
async fn a_lost_answer_does_not_put_a_save_back_twice() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    news(&mut ws, 1, "woke", "").await;
    let id = s.app.homes().unwrap()[0].id;
    let first = s.app.home(id).unwrap().saves().unwrap()[0].id;
    s.app.restore(id, first).unwrap();
    assert_eq!(next(&mut ws).await["type"], "want");
    say(&mut ws, json!({ "type": "save", "data": "cd".repeat(144) })).await;
    assert_eq!(next(&mut ws).await["type"], "load");
    drop(ws);
    let mut ws = s.connect(&t).await.unwrap();
    say(&mut ws, pet("pip")).await;
    news(&mut ws, 2, "woke", "").await; // nothing asked in between
}

#[tokio::test]
async fn a_new_egg_on_a_new_stick_does_not_write_over_the_pet_before() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    news(&mut ws, 1, "woke", "").await;
    let mut other = pet("bo");
    other["id"] = json!(8);
    say(&mut ws, other).await;
    news(&mut ws, 2, "woke", "").await;
    let id = s.app.homes().unwrap()[0].id;
    let home = s.app.home(id).unwrap();
    let mut all: Vec<_> = home.pets().unwrap().iter().map(|p| (p.name.clone(), p.gen)).collect();
    all.sort();
    assert_eq!(all, [("bo".to_string(), 1), ("pip".to_string(), 0)]);
}

#[tokio::test]
async fn the_code_of_a_deleted_home_is_dead() {
    let s = start().await;
    s.pair().await;
    let h = s.app.homes().unwrap().remove(0);
    let code = s.app.new_code(Some(h.id)).unwrap();
    s.app.set_aside(h.id, true).unwrap();
    s.app.delete_home(h.id, &s.app.homes().unwrap()[0].slug).unwrap();
    assert!(s.pair_with(&code).await.is_none());
}

#[tokio::test]
async fn push_to_talk_voice_frame_is_accepted_and_replied() {
    let s = start().await;
    let token = s.pair().await;
    let mut ws = s.connect(&token).await.unwrap();
    say(&mut ws, pet("pip")).await;
    assert_eq!(next(&mut ws).await["type"], "want");

    // Valid 8 kHz IMA-ADPCM voice frame -> Hub replies & logs voice note
    say(&mut ws, json!({ "type": "voice", "rate": 8000, "hex": "0123456789abcdef0123456789abcdef" })).await;
    let reply = next(&mut ws).await;
    assert_eq!(reply["type"], "mail");
    assert!(reply["text"].as_str().unwrap().contains("Heard you"));
    let h = s.app.homes().unwrap()[0].id;
    let hist = s.app.home(h).unwrap().history("Voice note", 10).unwrap();
    assert_eq!(hist.len(), 1);

    // Malformed / oversized voice frame -> safely ignored (no crash)
    say(&mut ws, json!({ "type": "voice", "rate": 8000, "hex": "zzzz" })).await;
}

#[tokio::test]
async fn a_whole_save_is_kept() {
    // SAVE_SIZE in core/save.h is 824 bytes, sent as hex.
    let data = "ab".repeat(824);
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    say(&mut ws, pet("pip")).await;
    assert_eq!(next(&mut ws).await["type"], "want");
    say(&mut ws, json!({ "type": "save", "data": data })).await;
    news(&mut ws, 1, "woke", "").await; // the save was heard before this
    let id = s.app.homes().unwrap()[0].id;
    assert_eq!(s.app.home(id).unwrap().saves().unwrap().len(), 1);
}
