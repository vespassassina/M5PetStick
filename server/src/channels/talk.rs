//! You write to him. The Hub asks Telegram; nothing has to reach the Hub.
//!
//! The words are a fixed list. Anything else is kept in his History and can
//! change nothing.

use super::{load, name, send, update, Channel, Chat};
use crate::app::{random, App, Push};
use crate::store::{now, Home, Res};
use serde_json::{json, Value};
use std::time::{Duration, Instant};

const LONG: u64 = 50;
const STRANGERS: usize = 5;
const WORDS: &str = "I know these words: how are you, picture, where are you, come home, hush.";

/// Asks for new messages until the channel is gone.
pub(crate) async fn poll(app: App, channel: u32) {
    loop {
        if load(&app).map_or(false, |c| c.channel(channel).is_none()) {
            return;
        }
        let asked = Instant::now();
        let done = once(&app, channel, 0).await;
        if done.is_err() {
            tokio::time::sleep(Duration::from_secs(30)).await;
        } else if asked.elapsed() < Duration::from_secs(1) {
            tokio::time::sleep(Duration::from_secs(1)).await;
        }
    }
}

/// One request for new messages, and an answer to each. `at` 0 is now.
pub async fn once(app: &App, channel: u32, at: i64) -> Res<()> {
    let cfg = load(app)?;
    let Some(c) = cfg.channel(channel).filter(|c| c.kind == "telegram").cloned() else { return Ok(()) };
    let at = if at == 0 { now() } else { at };
    let kept = format!("tg:{channel}");
    let offset: i64 = app.get(&kept).and_then(|v| v.parse().ok()).unwrap_or(0);
    let http = send::client(Duration::from_secs(LONG + 15))?;
    let answer = http
        .post(send::telegram(&c, "getUpdates"))
        .json(&json!({ "offset": offset, "timeout": LONG, "allowed_updates": ["message"] }))
        .send()
        .await
        .map_err(send::plain)?;
    if !answer.status().is_success() {
        return Err(format!("Telegram answered {}", answer.status().as_u16()).into());
    }
    let body: Value = answer.json().await.map_err(send::plain)?;
    for u in body["result"].as_array().into_iter().flatten() {
        let id = u["update_id"].as_i64().unwrap_or(0);
        if id < app.get(&kept).and_then(|v| v.parse().ok()).unwrap_or(0) {
            continue;
        }
        // Kept first: a message is answered once, whatever happens next.
        app.set(&kept, Some(&(id + 1).to_string()))?;
        let m = &u["message"];
        let (Some(chat), Some(text), Some("private")) = (m["chat"]["id"].as_i64(), m["text"].as_str(), m["chat"]["type"].as_str()) else {
            continue;
        };
        let who: String = m["from"]["first_name"].as_str().unwrap_or("Someone").chars().filter(|c| !c.is_control()).take(40).collect();
        answer_one(app, channel, chat, &who, text, at).await?;
    }
    Ok(())
}

async fn answer_one(app: &App, channel: u32, chat: i64, who: &str, text: &str, at: i64) -> Res<()> {
    let code = format!("{:06}", u32::from_le_bytes(random::<4>()?) % 1_000_000);
    // A stranger gets a code once, and then silence.
    let (c, known) = update(app, |cfg| {
        let c = cfg.channels.iter_mut().find(|c| c.id == channel)?;
        let known = c.chats.iter().find(|x| x.id == chat).map(|x| x.ok);
        if known.is_none() && c.chats.iter().filter(|x| !x.ok).count() < STRANGERS {
            c.chats.push(Chat { id: chat, name: who.to_string(), ok: false, code: code.clone() });
            return Some((c.clone(), Some(false)));
        }
        Some((c.clone(), known.filter(|ok| *ok)))
    })?
    .map_or((Channel::default(), None), |x| x);
    let (mut words, picture) = match known {
        None => return Ok(()),
        Some(false) => (format!("Give this code to my keeper: {code}. Until then I do not answer."), None),
        Some(true) => reply(app, c.home, text, at)?,
    };
    if known == Some(true) {
        if let Some(link) = super::deep_link(app, c.home, None) {
            words.push('\n');
            words.push_str(&link);
        }
    }
    let cfg = load(app)?;
    if let Err(e) = send::send(&cfg, &c, chat, &name(app, c.home), &words, picture).await {
        app.home(c.home)?.log(&format!("Telegram: an answer did not go: {e}"));
    }
    Ok(())
}

fn latest(home: &Home) -> Option<Vec<u8>> {
    let id = home.pictures(None).ok()?.first()?.id;
    home.picture_file(id, true).ok()
}

/// 08:00 tomorrow, or today before that.
fn morning(app: &App, at: i64) -> i64 {
    let hour = |t: i64| chrono::Timelike::hour(&app.local(t));
    let mut t = at - at % 3600 + 3600;
    for _ in 0..48 {
        if hour(t) == 8 {
            break;
        }
        t += 3600;
    }
    t
}

fn reply(app: &App, id: i64, text: &str, at: i64) -> Res<(String, Option<Vec<u8>>)> {
    let home = app.home(id)?;
    let said: String = text.chars().filter(|c| !c.is_control()).take(200).collect();
    home.add_news(at, 0, "wrote", &said, "", 0, "")?;
    let said = said.trim().to_lowercase();
    let said = said.trim_end_matches(['?', '!', '.']).trim();
    let pet = home.pet()?;
    let state = pet.map(|p| p.state).unwrap_or_default();
    let number = |k: &str| state[k].as_i64().unwrap_or(100);
    let doing = state["doing"].as_str().unwrap_or("");
    let mut picture = None;
    let words = match said {
        "/start" => format!("Hello. It is {}. {WORDS}", name(app, id)),
        "how are you" => {
            picture = latest(&home);
            if number("rest") < 30 {
                "I am sleepy.".into()
            } else if number("food") < 30 {
                "I am thinking about dinner.".into()
            } else if number("fun") < 30 {
                "I am ready for some fun.".into()
            } else {
                "I am good.".into()
            }
        }
        "picture" => {
            picture = latest(&home);
            if picture.is_some() { "Here I am.".into() } else { "I have no picture yet.".into() }
        }
        "where are you" => match doing {
            "at sea" => {
                let sailed = home.history("sailed", 20)?.into_iter().find(|n| n.what == "sailed");
                match sailed {
                    Some(n) => format!("I am on a trip. Day {}.", (at - n.at).max(0) / 86400 + 1),
                    None => "I am on a trip.".into(),
                }
            }
            "asleep" => "I am at home, asleep.".into(),
            "out" => "I am out on the island.".into(),
            _ => "I am at home.".into(),
        },
        "come home" => {
            if doing == "at sea" {
                if app.online(id) {
                    app.push(id, Push::Send(json!({ "type": "come" }).to_string()));
                } else {
                    home.set("come", Some("1"))?;
                }
                "Coming home.".into()
            } else {
                "I am here already.".into()
            }
        }
        "hush" => {
            app.set(&format!("hush_until:{id}"), Some(&morning(app, at).to_string()))?;
            "Quiet until morning.".into()
        }
        _ => WORDS.into(),
    };
    // Away from the Hub he answers with what was last heard, and says so.
    let seen = app.row(id)?.seen;
    let words = if app.online(id) || seen == 0 || said == "hush" {
        words
    } else {
        format!("As of {}: {words}", app.local(seen).format("%Y-%m-%d %H:%M"))
    };
    Ok((words, picture))
}
