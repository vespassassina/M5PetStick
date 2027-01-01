//! His own home page (`/p/{slug}/site`).
mod common;
use common::*;

fn part<'a>(page: &'a str, attr: &str) -> &'a str {
    let from = page.find(attr).unwrap_or_else(|| panic!("no {attr}")) + attr.len() + 2;
    &page[from..from + page[from..].find('"').unwrap()]
}

/// Everything that makes the page his, without the visitor counter.
fn arrangement(page: &str) -> String {
    let design = ["data-site-layout", "data-site-theme", "data-site-pattern", "data-site-frame"].map(|a| part(page, a).to_string()).join(" ");
    let order: Vec<&str> = page.split("data-part=\"").skip(1).map(|s| &s[..s.find('"').unwrap()]).collect();
    format!("{design} {order:?} {}", part(page, "name=\"tune\" value"))
}

#[tokio::test]
async fn his_page_has_his_things_stays_put_and_only_the_owner_redecorates() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    picture(&mut ws, 1, 11, 0x07E0).await;
    picture(&mut ws, 2, 22, 0xF800).await;
    let home = s.app.homes().unwrap()[0].clone();
    let db = s.app.home(home.id).unwrap();
    db.add_news(petstick::now(), 0, "played", "<script>alert(1)</script> ball day", "island", 0, "").unwrap();
    let shots = db.pictures(None).unwrap();
    db.hide_picture(shots[0].id, true).unwrap();

    let c = reqwest::Client::builder().redirect(reqwest::redirect::Policy::none()).build().unwrap();
    let url = s.url(&format!("/p/{}/site", home.slug));
    let get = || async { c.get(&url).send().await.unwrap().text().await.unwrap() };
    let first = get().await;

    for want in ["Home Page!", "Visitor #000001", "data-part=\"film\"", "data-part=\"music\"", "data-part=\"art\"", "data-part=\"diary\"", "data-part=\"photos\"", "ball day"] {
        assert!(first.contains(want), "{want}");
    }
    assert!(!first.contains("<script>alert(1)"), "his diary is escaped");
    assert!(first.contains(&format!("/pic/{}.png", shots[1].id)));
    assert!(!first.contains(&format!("/pic/{}.png", shots[0].id)), "a hidden photo stays hidden");
    assert!(!first.contains("src=\"http"), "nothing from elsewhere");

    let second = get().await;
    assert!(second.contains("Visitor #000002"));
    assert_eq!(arrangement(&first), arrangement(&second));

    let redo = s.url(&format!("/p/{}/site/redo", home.slug));
    c.post(&redo).send().await.unwrap();
    assert_eq!(arrangement(&first), arrangement(&get().await), "a visitor cannot redecorate");

    let r = c.post(s.url("/login")).form(&[("password", "correct horse")]).send().await.unwrap();
    let session = r.headers()["set-cookie"].to_str().unwrap().split(';').next().unwrap().to_string();
    let mut seen = vec![arrangement(&first)];
    for _ in 0..3 {
        c.post(&redo).header("cookie", &session).send().await.unwrap();
        seen.push(arrangement(&get().await));
    }
    seen.sort();
    seen.dedup();
    assert!(seen.len() >= 3, "redecorating changes the page: {seen:?}");

    // Every tab of his page links to it.
    for tab in ["", "/pics", "/life", "/tree"] {
        let page = c.get(s.url(&format!("/p/{}{tab}", home.slug))).header("cookie", &session).send().await.unwrap().text().await.unwrap();
        let nav = page.split("<nav class=\"tabs pill-tabs\">").nth(1).and_then(|n| n.split("</nav>").next()).unwrap_or("");
        assert!(nav.contains(&format!("href=\"/p/{}/site\"", home.slug)), "{tab}: no link to his website");
    }
}
