//! Where things live on the Hub, and each pet's own look.

mod common;

use common::*;
use serde_json::json;

fn client() -> reqwest::Client {
    reqwest::Client::builder().redirect(reqwest::redirect::Policy::none()).build().unwrap()
}

async fn owner(s: &Server) -> reqwest::Client {
    let r = client().post(s.url("/login")).form(&[("password", "correct horse")]).send().await.unwrap();
    let cookie = r.headers()["set-cookie"].to_str().unwrap().split(';').next().unwrap().to_string();
    let mut headers = reqwest::header::HeaderMap::new();
    headers.insert(reqwest::header::COOKIE, cookie.parse().unwrap());
    reqwest::Client::builder().default_headers(headers).redirect(reqwest::redirect::Policy::none()).build().unwrap()
}

async fn read(c: &reqwest::Client, s: &Server, path: &str) -> String {
    c.get(s.url(path)).send().await.unwrap().text().await.unwrap()
}

#[tokio::test]
async fn a_pets_settings_are_six_groups_and_hold_only_what_is_his() {
    let s = start().await;
    let mut ws = s.connect(&s.pair().await).await.unwrap();
    hello(&mut ws, "Momo").await;
    let c = owner(&s).await;

    let general = read(&c, &s, "/h/momo").await;
    for tab in ["General", "Music", "Messages", "Sharing", "Maker", "Stick &amp; backup"] {
        assert!(general.contains(&format!(">{tab}</a>")), "{tab}");
    }
    assert!(general.contains(r#"action="/h/momo/rename""#) && general.contains(r#"action="/h/momo/look""#));
    assert!(!general.contains("Sleeps after"), "a switch that does nothing");
    assert_eq!(general.matches("Listens for Claude").count() + general.matches("Claude buddy").count(), 1);

    assert!(read(&c, &s, "/h/momo?tab=music").await.contains("Custom RTTTL"));
    assert!(read(&c, &s, "/h/momo?tab=messages").await.contains(r#"name="find""#));
    assert!(!read(&c, &s, "/h/momo?tab=sharing").await.contains("Privacy"), "one filter for all pets is not his");
    let stick = read(&c, &s, "/h/momo?tab=stick").await;
    assert!(stick.contains("Battery") && stick.contains("/h/momo/export/0") && stick.contains("/h/momo/pair"));
}

#[tokio::test]
async fn the_hubs_settings_are_four_groups() {
    let s = start().await;
    let c = owner(&s).await;
    let general = read(&c, &s, "/system").await;
    for tab in ["General", "AI &amp; voice", "Channels", "Server"] {
        assert!(general.contains(&format!(">{tab}</a>")), "{tab}");
    }
    assert!(!general.contains(">Homes</a>") && general.contains(r#"name="password""#));
    let ai = read(&c, &s, "/system/ai").await;
    assert!(ai.contains(r#"name="provider""#) && ai.contains(r#"name="mode""#) && ai.contains(r#"name="agent""#));
    assert!(read(&c, &s, "/system/channels").await.contains("Privacy"));
}

#[tokio::test]
async fn the_front_page_names_its_two_doors() {
    let s = start().await;
    let front = reqwest::get(s.url("/")).await.unwrap().text().await.unwrap();
    assert!(front.contains("<span>Manual</span>") && front.contains("<span>Settings</span>"));
}

#[tokio::test]
async fn a_picture_is_hidden_from_the_photos_page_by_the_owner_alone() {
    let s = start().await;
    let mut ws = s.connect(&s.pair().await).await.unwrap();
    hello(&mut ws, "Momo").await;
    picture(&mut ws, 1, 1, 0x1234).await;
    let c = owner(&s).await;
    assert!(read(&c, &s, "/p/momo/pics").await.contains(r#"action="/h/momo/picture""#));
    let anyone = reqwest::get(s.url("/p/momo/pics")).await.unwrap().text().await.unwrap();
    assert!(!anyone.contains("/h/momo/picture"));
}

#[tokio::test]
async fn a_baby_wears_the_hubs_colours_and_picks_his_own_when_he_grows() {
    let s = start().await;
    let mut ws = s.connect(&s.pair().await).await.unwrap();
    hello(&mut ws, "Momo").await;
    let baby = read(&owner(&s).await, &s, "/p/momo").await;
    assert!(baby.contains(r#"data-look="classic""#) && !baby.contains(r#"class="banner""#));

    let mut grown = pet("Momo");
    grown["stage"] = json!("teen");
    say(&mut ws, grown).await;
    tokio::time::sleep(std::time::Duration::from_millis(200)).await;

    let c = owner(&s).await;
    let teen = read(&c, &s, "/p/momo").await;
    assert!(!teen.contains(r#"data-look="classic""#), "a colour set of his own");
    assert!(teen.contains(r#"class="banner""#) && teen.contains(r#"class="motto""#));
    let front = read(&c, &s, "/").await;
    assert!(front.contains("data-look="), "his card wears it too");

    // the owner says otherwise, then hands the choice back
    c.post(s.url("/h/momo/look")).form(&[("look", "sea")]).send().await.unwrap();
    assert!(read(&c, &s, "/p/momo/life").await.contains(r#"data-look="sea""#));
    c.post(s.url("/h/momo/look")).form(&[("look", "")]).send().await.unwrap();
    assert_eq!(read(&c, &s, "/p/momo").await, teen);
}

#[tokio::test]
async fn a_pet_put_aside_is_still_in_the_owners_reach() {
    let s = start().await;
    let mut ws = s.connect(&s.pair().await).await.unwrap();
    hello(&mut ws, "Momo").await;
    picture(&mut ws, 1, 1, 0x1234).await;
    let c = owner(&s).await;
    assert!(!read(&c, &s, "/system").await.contains(r#"href="/h/momo""#));
    c.post(s.url("/h/momo/aside")).form(&[("aside", "1")]).send().await.unwrap();

    assert!(read(&c, &s, "/system").await.contains(r#"href="/h/momo""#), "a way back to him");
    assert!(read(&c, &s, "/p/momo/pics").await.contains(r#"action="/h/momo/picture""#));
    assert_eq!(c.get(s.url("/p/momo/pics")).send().await.unwrap().status(), 200);
    assert_eq!(c.get(s.url("/p/momo/show")).send().await.unwrap().status(), 200);
    assert_eq!(reqwest::get(s.url("/p/momo/pics")).await.unwrap().status(), 404);
}
