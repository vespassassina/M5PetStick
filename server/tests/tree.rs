mod common;
use common::*;
use serde_json::json;

async fn get(s: &Server, path: &str) -> String {
    reqwest::get(s.url(path)).await.unwrap().text().await.unwrap()
}

/// thing, strength, from and day: eight hex digits a twig, as the stick sends them.
fn twig(thing: u8, strength: i8, from: u16, day: u16) -> String {
    format!("{thing:02x}{:02x}{:04x}", strength as u8, from << 14 | day)
}

/// News answers, so what was said before it has been heard.
async fn heard(ws: &mut Ws) {
    news(ws, 1, "fed", "yum").await;
}

async fn settle(ws: &mut Ws, data: &str) {
    say(ws, json!({ "type": "tree", "id": 7, "day": 9, "data": data })).await;
    heard(ws).await;
}

#[tokio::test]
async fn each_twig_says_what_it_is_and_why() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    // bold, food, fish (liked), cake (disliked), born with the stars
    let data = [twig(0, -40, 0, 1), twig(5, 20, 1, 3), twig(13, 30, 1, 4), twig(17, -55, 1, 9), twig(129, 30, 0, 1)].concat();
    settle(&mut ws, &data).await;
    picture(&mut ws, 1, 7, 0x001F).await;

    let page = get(&s, "/p/pip/tree").await;
    for said in ["careful", "food", "fish", "cake", "fish he ate", "cake he ate", "born that way", "what he does, and how you are with him", "Day 9", "thorn", "flower", "Temper", "Skills", "Hobbies", "Tastes", "Mind"] {
        assert!(page.contains(said), "{said} is missing");
    }
    assert!(!page.contains("bold|"), "one side of his temper, not both");
    assert!(page.contains("/p/pip/pic/1"), "the picture of the day it showed");
    assert!(get(&s, "/p/pip").await.contains("/p/pip/tree"));
    assert_eq!(reqwest::get(s.url("/p/nobody/tree")).await.unwrap().status(), 404);
}

#[tokio::test]
async fn one_tree_a_night_and_the_slider_goes_back() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    let home = s.app.home(s.app.homes().unwrap()[0].id).unwrap();
    let gen = home.pets().unwrap()[0].gen;
    home.keep_tree(gen, "2026-01-01", 1, &twig(0, 10, 0, 1)).unwrap();
    settle(&mut ws, &twig(5, 20, 1, 9)).await;
    settle(&mut ws, &[twig(5, 20, 1, 9), twig(13, 30, 1, 9)].concat()).await;
    assert_eq!(home.trees(gen).unwrap().len(), 2, "the last of the day wins");

    let first = get(&s, "/p/pip/tree?d=0").await;
    assert!(first.contains("2026-01-01") && first.contains("bold") && !first.contains("fish he ate"));
    assert!(first.contains("type=\"range\""));
    assert!(get(&s, "/p/pip/tree").await.contains("fish he ate"));
}

#[tokio::test]
async fn past_pets_stand_beside_and_nonsense_is_dropped() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    let home = s.app.home(s.app.homes().unwrap()[0].id).unwrap();
    for data in ["zz".repeat(4), "ab".into(), "00".repeat(400)] {
        settle(&mut ws, &data).await;
    }
    say(&mut ws, json!({ "type": "tree", "id": 99999, "day": 1, "data": twig(0, 1, 0, 1) })).await;
    heard(&mut ws).await;
    assert!(home.trees(0).unwrap().is_empty());
    // unknown things are passed over, typed text never shows
    settle(&mut ws, &[twig(240, 5, 1, 1), twig(5, 20, 1, 2)].concat()).await;
    say(&mut ws, json!({ "type": "tree", "id": 7, "day": 9, "data": "<b>hello</b>" })).await;
    heard(&mut ws).await;
    assert!(!get(&s, "/p/pip/tree").await.contains("hello"));

    home.saw(8, 1, "Ember", "Baby", &json!({})).unwrap();
    let ember = home.pets().unwrap().into_iter().find(|p| p.name == "Ember").unwrap().gen;
    home.keep_tree(ember, "2027-01-01", 3, &twig(5, 20, 1, 2)).unwrap();
    let page = get(&s, "/p/pip/tree").await;
    assert_eq!(page.matches("class=\"card tree-past\"").count(), 1);
    let older = get(&s, "/p/pip/tree?pet=0").await;
    assert!(older.contains("<svg class=\"tree\"") && older.contains("food") && older.contains("tree?pet=1\""));
}
