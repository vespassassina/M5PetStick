//! Spoken commands. The stick records, a speech endpoint writes it down, a short
//! word list picks the command. Words the list does not know go to the brain
//! (director.rs), if it is on: it may pick one of the same commands and reply.
//! Sound is never kept. The key lives in `voice.json` (0600) and is never shown.

use crate::agent;
use crate::app::{App, Push};
use crate::director;
use crate::html::esc;
use crate::maker;
use crate::store::Res;
use crate::system::{alert, button, choice, field, Admin};
use axum::extract::{Form, State};
use axum::response::Html;
use serde::{Deserialize, Serialize};
use serde_json::{json, Value};
use std::collections::HashMap;
use std::io::Write;
use std::os::unix::fs::OpenOptionsExt;
use std::time::Duration;

/// Where the Parakeet container of server/stt/ listens.
const LOCAL: &str = "http://127.0.0.1:8096/v1/audio/transcriptions";
/// The longest the stick records (core/voice_stream.h): 5 s at 16 kHz, two samples a byte.
pub(crate) const MOST: usize = 5 * 16000 / 2;

#[derive(Clone, Copy, Default, PartialEq, Eq, Serialize, Deserialize)]
#[serde(rename_all = "lowercase")]
pub enum Mode {
    #[default]
    Off,
    Local,
    Custom,
}

#[derive(Clone, Default, Serialize, Deserialize)]
#[serde(default)]
pub struct Config {
    pub mode: Mode,
    pub url: String,
    pub api_key: String,
    pub model: String,
}

pub fn load(app: &App) -> Res<Config> {
    match std::fs::read(app.dir().join("voice.json")) {
        Ok(b) => Ok(serde_json::from_slice(&b)?),
        Err(e) if e.kind() == std::io::ErrorKind::NotFound => Ok(Config::default()),
        Err(e) => Err(e.into()),
    }
}

pub fn save(app: &App, cfg: &Config) -> Res<()> {
    let tmp = app.dir().join("voice.json.new");
    let _ = std::fs::remove_file(&tmp);
    let mut f = std::fs::OpenOptions::new().write(true).create_new(true).mode(0o600).open(&tmp)?;
    f.write_all(&serde_json::to_vec_pretty(cfg)?)?;
    f.sync_all()?;
    std::fs::rename(&tmp, app.dir().join("voice.json"))?;
    Ok(())
}

// ---- sound ----

const INDEX: [i32; 8] = [-1, -1, -1, -1, 2, 4, 6, 8];
const STEP: [i32; 89] = [
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107,
    118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
    1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894,
    6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794,
    32767,
];

/// The stick's IMA-ADPCM (core/voice_stream.cpp), low nibble first, from a clean start.
fn decode(adpcm: &[u8]) -> Vec<i16> {
    let (mut pred, mut index) = (0i32, 0i32);
    let mut out = Vec::with_capacity(adpcm.len() * 2);
    for code in adpcm.iter().flat_map(|b| [b & 15, b >> 4]) {
        let step = STEP[index as usize];
        let mut d = step >> 3;
        for (bit, part) in [(4, step), (2, step >> 1), (1, step >> 2)] {
            if code & bit != 0 {
                d += part;
            }
        }
        pred = (pred + if code & 8 != 0 { -d } else { d }).clamp(-32768, 32767);
        index = (index + INDEX[(code & 7) as usize]).clamp(0, 88);
        out.push(pred as i16);
    }
    out
}

/// A 16 kHz mono WAV, brought up to a good level: the stick's microphone is quiet.
fn wav(pcm: &[i16]) -> Vec<u8> {
    let peak = pcm.iter().map(|s| i32::from(*s).abs()).max().unwrap_or(0);
    // At most 16 times, so a silent room does not become a roar.
    let gain = if peak == 0 { 1.0 } else { (29000.0 / peak as f32).clamp(1.0, 16.0) };
    let bytes = pcm.len() as u32 * 2;
    let mut w = Vec::with_capacity(44 + bytes as usize);
    w.extend(b"RIFF");
    w.extend((36 + bytes).to_le_bytes());
    w.extend(b"WAVEfmt ");
    for v in [16u32, 0x0001_0001, 16000, 32000, 0x0010_0002] {
        w.extend(v.to_le_bytes());
    }
    w.extend(b"data");
    w.extend(bytes.to_le_bytes());
    for s in pcm {
        w.extend(((f32::from(*s) * gain) as i16).to_le_bytes());
    }
    w
}

// ---- words ----

/// (command, its number, the words that mean it). The first that matches wins,
/// so "good night" is sleep before "good" is a pat.
const WORDS: [(&str, u64, &[&str]); 12] = [
    ("sleep", 0, &["sleep", "nap", "bed", "night"]),
    ("feed", 0, &["feed", "eat", "food", "apple", "hungry"]),
    ("dance", 0, &["dance", "dancing"]),
    ("guitar", 0, &["guitar", "tune", "song", "sing", "music"]),
    ("play", 0, &["play", "ball"]),
    ("place", 0, &["paris"]),
    ("place", 1, &["rome"]),
    ("place", 2, &["pisa"]),
    ("cave", 0, &["cave", "explore"]),
    ("pet", 0, &["pet", "love", "cuddle", "hug", "good"]),
    ("say", 0, &["hello", "hi"]),
    ("stackchan", 0, &["friend"]),
];

fn words(text: &str) -> Vec<String> {
    text.to_ascii_lowercase()
        .split(|c: char| !c.is_ascii_alphanumeric() && c != '\'')
        .filter(|w| !w.is_empty())
        .map(str::to_string)
        .collect()
}

fn command(text: &str) -> Option<(&'static str, u64)> {
    let said = words(text);
    WORDS.iter().find(|(_, _, any)| said.iter().any(|w| any.contains(&w.as_str()))).map(|(c, a, _)| (*c, *a))
}

fn ctrl(cmd: &str, arg: u64, say: &str) -> String {
    json!({ "type": "ctrl", "cmd": cmd, "arg": arg, "say": say }).to_string()
}

/// What goes back for a command: first what he understood, then the doing of it.
fn act((cmd, arg): (&str, u64), say: &str) -> Vec<String> {
    match cmd {
        "say" => vec![ctrl("say", 0, "hello!")],
        _ => vec![ctrl("say", 0, say), ctrl(cmd, arg, "")],
    }
}

/// Words that ran into nothing, shown back so the speaker sees what was heard.
fn puzzled(text: &str) -> Vec<String> {
    let heard = words(text).join(" ");
    let say = match heard.len() {
        0 => "heard nothing".into(),
        1..=15 => format!("{heard}?"),
        _ => format!("{}..?", &heard[..13]),
    };
    vec![ctrl("say", 0, &say)]
}

/// What the brain may pick, by name: the word list's commands, no others.
const PICKS: [(&str, &str, u64); 10] = [
    ("feed", "feed", 0),
    ("sleep", "sleep", 0),
    ("dance", "dance", 0),
    ("play", "play", 0),
    ("guitar", "guitar", 0),
    ("pet", "pet", 0),
    ("cave", "cave", 0),
    ("paris", "place", 0),
    ("rome", "place", 1),
    ("pisa", "place", 2),
];

/// The brain's answer, held to the list. None when it says nothing we can use.
fn brainy(raw: &str) -> Option<Vec<String>> {
    let v: Value = serde_json::from_str(raw.get(raw.find('{')?..=raw.rfind('}')?)?).ok()?;
    let say: String = v["say"].as_str().unwrap_or("").chars().filter(|c| c.is_ascii() && !c.is_control()).take(16).collect();
    let say = say.trim();
    let name = v["cmd"].as_str()?;
    if name == "none" {
        return (!say.is_empty()).then(|| vec![ctrl("say", 0, say)]);
    }
    let (_, cmd, arg) = PICKS.iter().find(|(n, _, _)| *n == name)?;
    Some(act((cmd, *arg), if say.is_empty() { name } else { say }))
}

/// What he is told to do, in a few words, for the log.
fn told(messages: &[String]) -> String {
    let each = messages.iter().filter_map(|m| serde_json::from_str::<Value>(m).ok()).map(|v| {
        let (cmd, arg) = (v["cmd"].as_str().unwrap_or(""), v["arg"].as_u64().unwrap_or(0));
        if cmd == "say" {
            return format!("\"{}\"", v["say"].as_str().unwrap_or(""));
        }
        PICKS.iter().find(|p| p.1 == cmd && p.2 == arg).map_or(cmd, |p| p.0).to_string()
    });
    each.collect::<Vec<_>>().join(", ")
}

/// "Can you make me a red hat?" is a wish: ("a", "red hat"). Only with a verb first and then
/// "a", "an" or "some", so "make him dance" is still a dance.
fn wish(text: &str) -> Option<(String, String)> {
    let said = words(text);
    let mut rest = said.iter().map(String::as_str).skip_while(|w| ["hey", "please", "can", "could", "would", "will", "you"].contains(w));
    if !["make", "draw", "build", "knit", "sew", "craft"].contains(&rest.next()?) {
        return None;
    }
    let mut rest = rest.skip_while(|w| ["me", "him", "us", "yourself"].contains(w));
    let article = rest.next().filter(|w| ["a", "an", "some"].contains(w))?;
    let what = rest.take_while(|w| !["please", "for", "and"].contains(w)).collect::<Vec<_>>().join(" ");
    let what: String = what.chars().take(24).collect();
    let what = what.trim();
    (!what.is_empty()).then(|| (article.into(), what.into()))
}

/// What goes back to the stick for these words, and who worked it out. Known words cost nothing.
async fn answer(app: &App, home: i64, text: &str) -> (Vec<String>, &'static str) {
    if let Some((article, what)) = wish(text) {
        app.push(home, Push::Send(ctrl("say", 0, "drawing...")));
        let made = maker::make(app, home, &what).await.unwrap_or_else(|e| {
            eprintln!("home {home}: making {what}: {e}");
            None
        });
        let Some(by) = made else {
            return (vec![ctrl("say", 0, "can't draw that")], "not made");
        };
        let say: String = format!("{article} {what}!").chars().take(16).collect();
        return (vec![ctrl("say", 0, &say)], by);
    }
    if let Some(c) = command(text) {
        return (act(c, c.0), "known word");
    }
    if words(text).is_empty() {
        return (puzzled(text), "nothing heard");
    }
    let names: Vec<&str> = PICKS.iter().map(|p| p.0).collect();
    let prompt = format!(
        "You are a small virtual pet. Your human said to you: {}. Pick what you do, only if it fits: {}, or none. \
         Reply ONLY JSON: {{\"cmd\":\"...\",\"say\":\"your reply, <=16 ascii\"}}",
        json!(text),
        names.join(", "),
    );
    match director::ask_text(app, home, &prompt, 60, 200).await {
        Ok(raw) => raw.and_then(|r| brainy(&r)),
        Err(e) => {
            eprintln!("home {home}: speech brain: {e}");
            None
        }
    }
    .map_or_else(|| (puzzled(text), "not understood"), |m| (m, "AI"))
}

// ---- the endpoint ----

async fn transcribe(cfg: &Config, sound: Vec<u8>) -> Res<String> {
    let url = if cfg.mode == Mode::Local { LOCAL } else { cfg.url.as_str() };
    let part = reqwest::multipart::Part::bytes(sound).file_name("voice.wav").mime_str("audio/wav")?;
    let mut form = reqwest::multipart::Form::new().part("file", part);
    let mut req = reqwest::Client::builder().timeout(Duration::from_secs(20)).build()?.post(url);
    if cfg.mode == Mode::Custom {
        if !cfg.model.is_empty() {
            form = form.text("model", cfg.model.clone());
        }
        if !cfg.api_key.is_empty() {
            req = req.bearer_auth(&cfg.api_key);
        }
    }
    let r = req.multipart(form).send().await?.error_for_status()?;
    let v: Value = r.json().await?;
    Ok(v["text"].as_str().ok_or("the answer has no \"text\"")?.chars().take(200).collect())
}

/// A whole recording from a stick. The answer goes back when it is ready.
pub(crate) fn hear(app: &App, id: i64, adpcm: Vec<u8>) {
    let app = app.clone();
    agent::tell(&app, id, "pet_voice", 0);
    tokio::spawn(async move {
        let send = |m: String| app.push(id, Push::Send(m));
        let note = |what: &str, back: &str| {
            if let Ok(home) = app.home(id) {
                home.talked(what, back);
            }
        };
        let cfg = load(&app).unwrap_or_default();
        if cfg.mode == Mode::Off {
            return send(ctrl("say", 0, "no speech set"));
        }
        let Ok(one) = app.voice().try_acquire() else {
            return send(ctrl("say", 0, "busy, again"));
        };
        let heard = transcribe(&cfg, wav(&decode(&adpcm))).await;
        drop(one); // the speech slot is not held while the AI thinks or draws
        match heard {
            Ok(text) => {
                let (messages, by) = answer(&app, id, &text).await;
                note(&format!("heard \"{text}\""), &format!("{} ({by})", told(&messages)));
                messages.into_iter().for_each(send);
            }
            Err(e) => {
                eprintln!("home {id}: speech: {e}");
                note("speech", &format!("no answer: {e}"));
                send(ctrl("say", 0, "speech is down"));
            }
        }
    });
}

// ---- the page ----

pub(crate) fn section(app: &App) -> String {
    let cfg = load(app).unwrap_or_default();
    let body = format!(
        r#"<form method="post" action="/system/speech" class="form card"><h3>Speech</h3>{}{}{}{}<div class="row">{}<button class="btn btn-ghost" name="test" value="1">Save and test</button></div></form>"#,
        choice(
            "Speech to text",
            "mode",
            cfg.mode as i64,
            &[(0, "Off"), (1, "Parakeet on this server"), (2, "Your own endpoint")],
        ),
        field("Endpoint (your own)", "url", "url", &format!(r#"value="{}" placeholder="https://…/v1/audio/transcriptions""#, esc(&cfg.url))),
        field("Model (if it asks for one)", "model", "text", &format!(r#"value="{}""#, esc(&cfg.model))),
        field("API key (leave blank to keep)", "api_key", "password", r#"autocomplete="new-password""#),
        button("Save", "primary"),
    );
    body
}

fn render(app: &App, said: &str) -> Html<String> {
    crate::system::ai_page(app, said)
}

pub async fn page(_: Admin, State(app): State<App>) -> Html<String> {
    render(&app, "")
}

pub async fn set_page(_: Admin, State(app): State<App>, Form(f): Form<HashMap<String, String>>) -> Html<String> {
    let get = |k: &str| f.get(k).map(String::as_str).unwrap_or("").trim();
    let mut cfg = load(&app).unwrap_or_default();
    cfg.mode = match get("mode") {
        "1" => Mode::Local,
        "2" => Mode::Custom,
        _ => Mode::Off,
    };
    let url = get("url");
    if url.is_empty() || url.starts_with("http://") || url.starts_with("https://") {
        cfg.url = url.chars().take(256).collect();
    }
    cfg.model = get("model").chars().take(64).collect();
    if !get("api_key").is_empty() {
        cfg.api_key = get("api_key").into();
    }
    if let Err(e) = save(&app, &cfg) {
        return render(&app, &alert("danger", &e.to_string()));
    }
    if get("test").is_empty() || cfg.mode == Mode::Off {
        return render(&app, &alert("success", "Saved."));
    }
    // Half a second of nothing: it only has to answer.
    let said = match transcribe(&cfg, wav(&[0; 8000])).await {
        Ok(_) => alert("success", "Saved. It answers."),
        Err(e) => alert("danger", &format!("Saved, but it does not answer: {e}")),
    };
    render(&app, &said)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn whole_words_pick_the_command() {
        for (said, want) in [
            ("Feed.", Some(("feed", 0))),
            ("Let's play ball!", Some(("play", 0))),
            ("Good night.", Some(("sleep", 0))),
            ("good boy", Some(("pet", 0))),
            ("Play guitar.", Some(("guitar", 0))), // not the ball
            ("play a tune for me", Some(("guitar", 0))),
            ("sing me a song", Some(("guitar", 0))),
            ("Go to Rome.", Some(("place", 1))),
            ("this is a carpet", None), // not "pet"
            ("", None),
        ] {
            assert_eq!(command(said), want, "{said}");
        }
    }

    #[test]
    fn the_brain_may_pick_the_guitar() {
        assert_eq!(brainy(r#"{"cmd":"guitar","say":"la la"}"#), Some(act(("guitar", 0), "la la")));
    }

    #[test]
    fn the_sound_is_decoded_as_the_stick_wrote_it() {
        // Same numbers as the core codec gives for these bytes.
        assert_eq!(decode(&[0x77, 0x77])[..2], [11, 41]);
        let w = wav(&[100, -100]);
        assert_eq!(w.len(), 48);
        assert_eq!(i16::from_le_bytes([w[44], w[45]]), 1600, "quiet sound is brought up, 16 times at most");
    }
}
