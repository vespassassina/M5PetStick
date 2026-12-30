mod common;
use common::*;
use futures_util::StreamExt;
use petstick::maker;
use tokio::time::{timeout, Duration};
use tokio_tungstenite::tungstenite::Message;

#[tokio::test]
async fn maker_asks_gives_and_pushes_hat_to_stick() {
    // SV9: A hat asked for on the page is pushed to the stick immediately and saved on his shelf
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    let home = s.app.homes().unwrap()[0].clone();

    // Generate 3 tries offline
    let tries = maker::generate_tries("red pirate hat", "clothes");
    assert_eq!(tries.len(), 3);
    assert_eq!(tries[0].w, 16);
    assert_eq!(tries[0].h, 12);

    // Give the first hat to the pet -> stored on shelf and pushed to stick over WebSocket
    let given = maker::give(&s.app, home.id, tries[0].clone()).unwrap();
    assert!(given.given);
    assert_eq!(maker::list(&s.app, home.id).unwrap().len(), 1);

    let msg = timeout(Duration::from_secs(2), async {
        while let Some(Ok(Message::Text(txt))) = ws.next().await {
            if txt.contains(r#""type":"made""#) {
                return Some(txt.to_string());
            }
        }
        None
    })
    .await
    .unwrap()
    .expect("stick did not receive made message");
    assert!(msg.contains(r#""k":1"#));
    assert!(msg.contains(r#""w":16"#));
    assert!(msg.contains(r#""h":12"#));
}

#[tokio::test]
async fn maker_caps_shelf_at_32_and_isolates_homes() {
    let s = start().await;
    let t1 = s.pair().await;
    let mut ws1 = s.connect(&t1).await.unwrap();
    hello(&mut ws1, "pip").await;
    let t2 = s.pair().await;
    let mut ws2 = s.connect(&t2).await.unwrap();
    hello(&mut ws2, "mochi").await;
    let homes = s.app.homes().unwrap();
    assert_eq!(homes.len(), 2);

    for i in 0..35 {
        let mut thing = maker::generate_tries(&format!("hat {i}"), "clothes").remove(0);
        thing.name = format!("hat {i}");
        maker::give(&s.app, homes[0].id, thing).unwrap();
    }
    let shelf0 = maker::list(&s.app, homes[0].id).unwrap();
    let shelf1 = maker::list(&s.app, homes[1].id).unwrap();
    assert_eq!(shelf0.len(), maker::MAX_THINGS);
    assert!(shelf1.is_empty(), "home 1 shelf must stay isolated");
}

#[tokio::test]
async fn maker_creates_and_pushes_ai_place_with_cap_8() {
    // Sprint 20: Ask for a place, send it to the stick over WebSocket, cap at 8 per pet
    let s = start().await;
    let t = s.pair().await;
    let mut ws = s.connect(&t).await.unwrap();
    hello(&mut ws, "pip").await;
    let home = s.app.homes().unwrap()[0].clone();

    let tries = maker::generate_places("crystal snow cavern");
    assert_eq!(tries.len(), 3);
    assert!(tries[0].seed > 0);
    maker::give_place(&s.app, home.id, tries[0].clone()).unwrap();

    let msg = timeout(Duration::from_secs(2), async {
        while let Some(Ok(Message::Text(txt))) = ws.next().await {
            if txt.contains(r#""type":"place""#) {
                return Some(txt.to_string());
            }
        }
        None
    })
    .await
    .unwrap()
    .expect("stick did not receive place message");
    assert!(msg.contains(r#""seed":"#));
    assert!(msg.contains("crystal snow cavern"));

    for i in 0..10 {
        let mut p = maker::generate_places(&format!("island {i}")).remove(0);
        p.name = format!("island {i}");
        maker::give_place(&s.app, home.id, p).unwrap();
    }
    assert_eq!(maker::list_places(&s.app, home.id).unwrap().len(), maker::MAX_PLACES);
}
