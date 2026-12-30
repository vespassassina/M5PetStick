mod common;
use common::*;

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
    for path in ["/system", "/system/basics", "/system/server", "/add", "/h/pip", "/h/pip?tab=history",
                 "/h/pip?tab=settings", "/h/pip?tab=stick", "/h/pip?tab=backup", "/h/pip?tab=log", "/h/pip?tab=pets", "/"] {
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
