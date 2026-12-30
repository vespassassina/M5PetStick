mod common;
use common::*;

const DAY: i64 = 1_800_000_000; // 2027-01-15, 09:00 in Rome

async fn get(s: &Server, path: &str) -> String {
    reqwest::get(s.url(path)).await.unwrap().text().await.unwrap()
}

#[tokio::test]
async fn a_day_becomes_one_post_of_several_sentences() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    let home = s.app.home(s.app.homes().unwrap()[0].id).unwrap();
    let rows = [("woke", "good morning", ""), ("fed", "yum <b>", ""), ("fed", "something to eat", ""), ("friend", "Ember came", ""), ("place", "back from paris", "paris"), ("grew", "", "")];
    for (i, (what, line, place)) in rows.iter().enumerate() {
        home.add_news(DAY + i as i64 * 60, 0, what, line, place, 0, "").unwrap();
    }
    home.add_news(DAY + 900, 0, "wrote", "meet me at the station", "", 0, "").unwrap();
    home.add_news(DAY - 86400, 0, "petted", "a cuddle", "", 0, "").unwrap();

    let page = get(&s, "/p/pip").await;
    assert_eq!(page.matches("<article").count(), 2, "one post a day");
    for said in ["I ate twice", "Ember came", "Paris", "I grew", "yum &lt;b&gt;", "2027-01-15", "2027-01-14", "cuddle"] {
        assert!(page.contains(said), "{said} is missing");
    }
    assert!(!page.contains("station"), "what people typed to him is not for the world");
    assert!(!page.contains("yum <b>"));
}

#[tokio::test]
async fn pictures_have_a_page_of_their_own() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    picture(&mut ws, 1, 7, 0x001F).await;

    let diary = get(&s, "/p/pip").await;
    assert!(diary.contains("/p/pip/pic/") && diary.contains("/p/pip/pics"));
    let grid = get(&s, "/p/pip/pics").await;
    assert!(grid.contains("/p/pip/pic/") && grid.contains("/p/pip/show#p"));
    let none = get(&s, "/p/pip/pics?album=friends").await;
    assert!(!none.contains("/p/pip/pic/1") || none.contains("album=friends"));
    assert_eq!(reqwest::get(s.url("/p/nobody/pics")).await.unwrap().status(), 404);
}

#[tokio::test]
async fn long_trips_appear_in_the_diary() {
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    let home = s.app.home(s.app.homes().unwrap()[0].id).unwrap();
    home.add_news(DAY, 0, "place", "back from alps", "alps", 0, "").unwrap();
    home.add_news(DAY - 86400, 0, "place", "back from sardinia", "sardinia", 0, "").unwrap();
    home.add_news(DAY - 2 * 86400, 0, "place", "back from italy", "italy", 0, "").unwrap();
    let page = get(&s, "/p/pip").await;
    for expected in ["the Alps", "My nose is still red", "Sardinia", "Rome and Pisa", "leaning towers"] {
        assert!(page.contains(expected), "{expected} missing from diary");
    }
}
