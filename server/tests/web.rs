mod common;
use common::*;
use serde_json::json;

fn client() -> reqwest::Client {
    reqwest::Client::builder().redirect(reqwest::redirect::Policy::none()).build().unwrap()
}

#[tokio::test]
async fn nothing_behind_the_cog_without_the_password() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    let id = s.app.homes().unwrap()[0].id;
    for path in ["/add", "/system", "/system/basics", "/system/server", "/system/full-backup",
                 "/h/pip", "/h/pip?tab=backup", "/h/pip/export/0"] {
        let r = client().get(s.url(path)).send().await.unwrap();
        assert_eq!(r.status(), 303, "{path}");
        assert!(r.headers()["location"].to_str().unwrap().starts_with("/login"), "{path}");
    }
    for path in ["/add", "/system/basics", "/system/order", "/h/pip/settings", "/h/pip/restore",
                 "/h/pip/aside", "/h/pip/delete", "/h/pip/pair", "/h/pip/picture"] {
        let r = client().post(s.url(path)).form(&[("bright", "3"), ("name", "pip")]).send().await.unwrap();
        assert_eq!(r.status(), 303, "{path}");
    }
    assert_eq!(s.app.homes().unwrap().len(), 1);
    assert_eq!(s.app.homes().unwrap()[0].id, id);
}

#[tokio::test]
async fn the_first_password_opens_system_and_a_wrong_one_does_not() {
    let s = start().await;
    let c = client();
    let page = c.get(s.url("/login")).send().await.unwrap().text().await.unwrap();
    assert!(page.contains("new-password"), "first time: choose one");
    let r = c.post(s.url("/login")).form(&[("password", "correct horse")]).send().await.unwrap();
    let cookie = r.headers()["set-cookie"].to_str().unwrap().to_string();
    assert!(cookie.contains("HttpOnly") && cookie.contains("SameSite=Strict"));
    let bad = c.post(s.url("/login")).form(&[("password", "wrong")]).send().await.unwrap();
    assert!(bad.headers().get("set-cookie").is_none());
    let session = cookie.split(';').next().unwrap();
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "<pip>&").await;
    for path in ["/system", "/system/basics", "/system/server", "/add", "/h/pip", "/h/pip?tab=music",
                 "/h/pip?tab=messages", "/h/pip?tab=maker", "/h/pip?tab=stick", "/system/ai", "/system/channels", "/"] {
        let r = c.get(s.url(path)).header("cookie", session).send().await.unwrap();
        assert_eq!(r.status(), 200, "{path}");
        let body = r.text().await.unwrap();
        assert!(!body.contains("<pip>"), "{path}: the stick's words are only words");
    }
    let added = c.post(s.url("/add")).header("cookie", session).send().await.unwrap();
    let body = added.text().await.unwrap();
    assert!(body.contains("data-code"), "a code to type in the stick");
    let full = c.get(s.url("/system/full-backup")).header("cookie", session).send().await.unwrap().bytes().await.unwrap();
    let names: Vec<String> = tar::Archive::new(std::io::Cursor::new(full.to_vec()))
        .entries().unwrap().map(|e| e.unwrap().path().unwrap().display().to_string()).collect();
    assert!(names.contains(&"shared.db".to_string()), "{names:?}");
    assert!(names.iter().any(|n| n.ends_with("home.db")), "{names:?}");
}

#[tokio::test]
async fn health() {
    let s = start().await;
    assert!(reqwest::get(s.url("/health")).await.unwrap().status().is_success());
}

#[tokio::test]
async fn a_backup_is_written_each_day_and_seven_are_kept() {
    let s = common::start().await;
    let into = tempfile::tempdir().unwrap();
    for day in 1..=9 {
        s.app.nightly(into.path(), &format!("2026-12-{day:02}")).unwrap();
    }
    s.app.nightly(into.path(), "2026-12-09").unwrap(); // once a day
    let mut names: Vec<String> = std::fs::read_dir(into.path()).unwrap().map(|e| e.unwrap().file_name().into_string().unwrap()).collect();
    names.sort();
    assert_eq!(names.len(), 7, "{names:?}");
    assert_eq!(names[0], "petstick-2026-12-03.tar");
    assert_eq!(names[6], "petstick-2026-12-09.tar");
}

#[tokio::test]
async fn beside_his_pages_is_a_guide_to_the_menus_he_has() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    let get = |path: &str| {
        let url = s.url(path);
        async move { reqwest::get(url).await.unwrap().text().await.unwrap() }
    };
    for path in ["/p/pip", "/p/pip/pics", "/p/pip/tree"] {
        let page = get(path).await;
        assert!(page.contains(r#"<aside class="guide"#), "{path}");
        for has in ["<b>Cheese</b>", "<b>Brush</b>", "<b>Drum</b>", "<b>Dance</b>"] {
            assert!(page.contains(has), "{path}: {has}");
        }
        for not_yet in ["<b>Fly</b>", "<b>Rocket</b>", "<b>Album</b>"] {
            assert!(!page.contains(not_yet), "{path}: {not_yet} is still a surprise");
        }
    }
    let mut older = pet("pip");
    older["has"] = serde_json::json!(1 << 1 | 1 << 13); // the house and the plane
    say(&mut ws, older).await;
    news(&mut ws, 1, "grew", "").await; // answered, so the pet before it has been heard
    let page = get("/p/pip").await;
    assert!(page.contains("<b>Fly</b>") && page.contains("<b>House</b>") && !page.contains("<b>Dance</b>"));
    let sheet = reqwest::get(s.url("/guide.png")).await.unwrap();
    assert_eq!(sheet.headers()["content-type"], "image/png");
}

#[tokio::test]
async fn the_manual_is_on_the_hub() {
    let s = start().await;
    let page = reqwest::get(s.url("/manual")).await.unwrap().text().await.unwrap();
    for section in ["Set up the stick", "Set up the Hub", "Claude on your computer", "Buttons", "Growing up"] {
        assert!(page.contains(&format!(">{section}</h2>")), "{section}");
        assert!(page.contains(&format!(">{section}</a>")), "{section} in the contents");
    }
    for made in ["<ol>", "<table>", "<code>", "<b>"] {
        assert!(page.contains(made), "{made}");
    }
    assert!(!page.contains("**") && !page.contains("|---"), "no raw Markdown");
    let front = reqwest::get(s.url("/")).await.unwrap().text().await.unwrap();
    assert!(front.contains(r#"href="/manual""#));
}

#[tokio::test]
async fn the_life_tab_shows_how_he_has_grown_and_keeps_the_rest_a_surprise() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    let mut now = pet("pip");
    now["stage"] = "pupil".into();
    now["kin"] = 5.into();
    now["build"] = "slim".into();
    say(&mut ws, now).await;
    news(&mut ws, 1, "grew", "").await; // answered, so the pet before it has been heard
    let page = reqwest::get(s.url("/p/pip/life")).await.unwrap().text().await.unwrap();
    for age in 0..3 {
        assert!(page.contains(&format!("--x:{age};--y:5")), "age {age}");
    }
    for later in 3..6 {
        assert!(!page.contains(&format!("--x:{later};--y:5")), "age {later} is still a surprise");
    }
    assert!(page.contains(r#"<li aria-current="true"><i class="grow" style="--x:8;--y:5""#), "his shape now");
    for other in [6, 7, 9] {
        assert!(!page.contains(&format!("--x:{other};--y:5")), "shape {other} is not given away");
    }
    assert!(!page.contains("chubby") && !page.contains("athletic"), "nor named");
    let sheet = reqwest::get(s.url("/growth.png")).await.unwrap();
    assert_eq!(sheet.headers()["content-type"], "image/png");
}

#[tokio::test]
async fn renaming_a_pet_sticks_across_reconnects() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;

    let c = reqwest::Client::builder().redirect(reqwest::redirect::Policy::none()).build().unwrap();
    let r = c.post(s.url("/login")).form(&[("password", "correct horse")]).send().await.unwrap();
    let session = r.headers()["set-cookie"].to_str().unwrap().split(';').next().unwrap().to_string();

    let r = c.post(s.url("/h/pip/rename")).header("cookie", &session).form(&[("name", "Mochi Star")]).send().await.unwrap();
    assert_eq!(r.status(), 303);

    // Stick reconnects and sends its default species name "pip" again: custom name must win!
    say(&mut ws, pet("pip")).await;
    news(&mut ws, 1, "woke", "").await;

    let page = reqwest::get(s.url("/p/pip")).await.unwrap().text().await.unwrap();
    assert!(page.contains("Mochi Star"), "renamed pet name should appear on his page");
}

#[tokio::test]
async fn encounter_cards_and_svg_download() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    let mut p = pet("pip");
    p["shiny"] = serde_json::json!(true);
    p["evo"] = serde_json::json!("Professor");
    p["critters"] = serde_json::json!(0b101);
    say(&mut ws, p).await;
    assert_eq!(next(&mut ws).await["type"], "want");
    news(&mut ws, 1, "pet_wed", "Got married!").await;

    let page = reqwest::get(s.url("/p/pip")).await.unwrap().text().await.unwrap();
    assert!(page.contains("Shiny") && page.contains("Professor") && page.contains("Critter Dex"));

    let cards = reqwest::get(s.url("/p/pip/cards")).await.unwrap().text().await.unwrap();
    assert!(cards.contains("Shiny Hatch") && cards.contains("Professor Evolution") && cards.contains("Wedding Day"));

    let svg = reqwest::get(s.url("/p/pip/card/0.svg")).await.unwrap();
    assert_eq!(svg.headers()["content-type"], "image/svg+xml; charset=utf-8");
    let body = svg.text().await.unwrap();
    assert!(body.contains("<svg") && body.contains("LEGENDARY") && body.contains("Shiny Hatch"));
}

#[tokio::test]
async fn rtttl_folder_library_and_online_search_pick() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;

    // Seed local <data_dir>/rtttl/ folder
    let rdir = s.dir.path().join("rtttl");
    std::fs::create_dir_all(&rdir).unwrap();
    std::fs::write(rdir.join("iron-man.rtttl"), "IronMan:d=4,o=5,b=90:a4,c,8c,8d,d,16f,16e,16f,16e\n").unwrap();

    let c = reqwest::Client::builder().redirect(reqwest::redirect::Policy::none()).build().unwrap();
    let r = c.post(s.url("/login")).form(&[("password", "correct horse")]).send().await.unwrap();
    let session = r.headers()["set-cookie"].to_str().unwrap().split(';').next().unwrap().to_string();

    // Settings page shows local library tune + rtttl.com search UI
    let html = c.get(s.url("/h/pip?tab=music")).header("cookie", &session).send().await.unwrap().text().await.unwrap();
    assert!(html.contains("Guitar · Local Library (1 tunes)") && html.contains("IronMan") && html.contains("Search rtttl.com"));

    // Picking a tune from rtttl.com saves it into rtttl/ and pushes to stick
    let pick = c
        .post(s.url("/h/pip/tunes/pick"))
        .header("cookie", &session)
        .form(&[("slug", "take-on-me"), ("tune", "TakeOnMe:d=4,o=4,b=160:8f#5,8f#5,8d5,8p,8b,8e5,8g#5,8a5,8b5")])
        .send()
        .await
        .unwrap();
    assert_eq!(pick.status(), 303);
    assert!(rdir.join("take-on-me.rtttl").is_file());
    let h = s.app.homes().unwrap()[0].id;
    assert!(s.app.home(h).unwrap().get("tune").unwrap().unwrap().starts_with("TakeOnMe:"));

    // Fake rtttl.com HTML search server test
    let listener = tokio::net::TcpListener::bind("127.0.0.1:0").await.unwrap();
    let addr = listener.local_addr().unwrap();
    let app = axum::Router::new().fallback(|| async {
        r#"<button data-rtttl="RickRoll:d=4,o=5,b=114:64c5,16p,4c#6,2d#6,8g#5" data-played-url="/ringtones/rick-roll/played"></button>"#
    });
    tokio::spawn(async move { axum::serve(listener, app).await.unwrap() });
    let found = petstick::tune::search_online("rick roll", &format!("http://{addr}")).await.unwrap();
    assert_eq!(found.len(), 1);
    assert_eq!(found[0].0, "rick-roll");
    assert!(found[0].2.contains(":32c5"));  // 64th normalized to 32nd
}

#[tokio::test]
async fn his_town_is_set_from_the_hub() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    let c = reqwest::Client::builder().redirect(reqwest::redirect::Policy::none()).build().unwrap();
    let r = c.post(s.url("/login")).form(&[("password", "correct horse")]).send().await.unwrap();
    let session = r.headers()["set-cookie"].to_str().unwrap().split(';').next().unwrap().to_string();
    let page = || async { c.get(s.url("/h/pip?tab=general")).header("cookie", &session).send().await.unwrap().text().await.unwrap() };
    // A stick that does not say its town gets no field: an empty one would wipe it
    assert!(!page().await.contains(r#"name="town""#));
    let mut p = pet("pip");
    p["town"] = json!("Lyon \"1\"");
    p["located"] = json!(0);
    say(&mut ws, p).await;
    tokio::time::sleep(std::time::Duration::from_millis(200)).await;
    let html = page().await;
    assert!(html.contains(r#"name="town""#) && html.contains("Lyon &quot;1&quot;") && html.contains("Not found yet"));
    let send = |town: &str, bright: &str| c.post(s.url("/h/pip/settings")).header("cookie", &session).form(&[("town", town), ("bright", bright)]).send();
    // Unchanged: not sent. Changed: sent, trimmed and clean
    assert_eq!(send("Lyon \"1\"", "3").await.unwrap().status(), 303);
    let m = next(&mut ws).await;
    assert!(m["type"] == "set" && m["bright"] == 3 && m.get("town").is_none(), "{m}");
    say(&mut ws, json!({ "type": "was_set" })).await;
    tokio::time::sleep(std::time::Duration::from_millis(100)).await;
    assert_eq!(send("  Os\tlo ", "3").await.unwrap().status(), 303);
    let m = next(&mut ws).await;
    assert_eq!(m["town"], "Oslo", "{m}");
    assert!(send(&"é".repeat(40), "3").await.unwrap().status() != 303);
}
