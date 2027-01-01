//! Sprint 14: a brain (Director). Off by default, fixed action list, strict daily cost limits.
//! Keys live in `ai.json` (0600, never in backups, never shown on any page).

use crate::app::{App, Push};
use crate::html::esc;
use crate::store::{now, Res};
use crate::system::{alert, button, choice, field, Admin};
use axum::extract::{Form, State};
use axum::response::{Html, IntoResponse, Response};
use rusqlite::params;
use serde::{Deserialize, Serialize};
use serde_json::{json, Value};
use std::io::Write;
use std::os::unix::fs::OpenOptionsExt;
use std::time::Duration;

pub(crate) const SCHEMA: &str = "
CREATE TABLE IF NOT EXISTS ai_cost(day TEXT, home INTEGER, calls INTEGER DEFAULT 0, in_tok INTEGER DEFAULT 0,
  out_tok INTEGER DEFAULT 0, microcents INTEGER DEFAULT 0, PRIMARY KEY(day, home));
";

const ALLOWED_DO: [&str; 5] = ["none", "dance", "sit", "look", "home"];
const ALLOWED_SFX: [&str; 7] = ["none", "happy", "chat", "hello", "dance", "gift", "no"];
const MEMORY_CAP: usize = 30;

#[derive(Clone, Serialize, Deserialize)]
#[serde(default)]
pub struct Config {
    pub enabled: bool,
    pub provider: String,         // "openai" (or local OpenAI-compatible) | "anthropic"
    pub endpoint: String,         // e.g. https://api.anthropic.com/v1/messages or http://localhost:11434/v1/chat/completions
    pub api_key: String,          // secret, never shown
    pub model: String,            // default: claude-haiku-4-5
    pub daily_limit_cents: u32,   // per pet, default 10 ($0.10/day)
    pub global_limit_cents: u32,  // all pets combined, default 50 ($0.50/day)
}

impl Default for Config {
    fn default() -> Self {
        Self {
            enabled: false,
            provider: "anthropic".into(),
            endpoint: "https://api.anthropic.com/v1/messages".into(),
            api_key: String::new(),
            model: "claude-haiku-4-5".into(),
            daily_limit_cents: 10,
            global_limit_cents: 50,
        }
    }
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Directive {
    pub action: String,
    pub emote: u8,
    pub say: String,
    pub sfx: String,
}

impl Directive {
    pub fn to_wire(&self) -> String {
        json!({"type":"act","do":self.action,"emote":self.emote,"say":self.say,"sfx":self.sfx}).to_string()
    }
}

pub fn load(app: &App) -> Res<Config> {
    match std::fs::read(app.dir().join("ai.json")) {
        Ok(b) => Ok(serde_json::from_slice(&b)?),
        Err(e) if e.kind() == std::io::ErrorKind::NotFound => Ok(Config::default()),
        Err(e) => Err(e.into()),
    }
}

pub fn save(app: &App, cfg: &Config) -> Res<()> {
    let tmp = app.dir().join("ai.json.new");
    let _ = std::fs::remove_file(&tmp);
    let mut f = std::fs::OpenOptions::new().write(true).create_new(true).mode(0o600).open(&tmp)?;
    f.write_all(&serde_json::to_vec_pretty(cfg)?)?;
    f.sync_all()?;
    std::fs::rename(&tmp, app.dir().join("ai.json"))?;
    Ok(())
}

/// Validates and sanitizes an AI JSON directive into the stick's strict fixed list.
pub fn parse_directive(raw: &str) -> Option<Directive> {
    let v: Value = serde_json::from_str(raw.trim()).ok()?;
    let action = v["do"].as_str().unwrap_or("none").to_lowercase();
    if !ALLOWED_DO.contains(&action.as_str()) {
        return None;
    }
    let emote = v["emote"].as_u64().unwrap_or(0);
    if emote >= 13 {
        return None;
    }
    let sfx = v["sfx"].as_str().unwrap_or("none").to_lowercase();
    if !ALLOWED_SFX.contains(&sfx.as_str()) {
        return None;
    }
    let say: String = v["say"]
        .as_str()
        .unwrap_or("")
        .chars()
        .filter(|c| c.is_ascii() && !c.is_control())
        .take(16)
        .collect();
    Some(Directive { action, emote: emote as u8, say, sfx })
}

/// Microcents (1 cent = 10_000 microcents) for a call based on model pricing.
fn cost_microcents(model: &str, in_tok: u64, out_tok: u64) -> i64 {
    let m = model.to_lowercase();
    // Per million tokens in cents: Haiku 10/50, Sonnet 200/1000, Opus 400/2000, local 0/0
    let (in_c, out_c) = if m.contains("local") || m.contains("ollama") {
        (0u64, 0u64)
    } else if m.contains("opus") {
        (400, 2000)
    } else if m.contains("sonnet") {
        (200, 1000)
    } else {
        (10, 50)
    };
    let mc = (in_tok * in_c + out_tok * out_c) / 100; // (tok * cents / 1e6) * 1e4 = tok * cents / 100
    mc.max(if in_c > 0 { 1 } else { 0 }) as i64
}

pub fn spent_today(app: &App, home: Option<i64>, day: &str) -> Res<(i64, i64)> {
    let db = app.db();
    let (calls, mc): (i64, i64) = match home {
        Some(h) => db.query_row(
            "SELECT COALESCE(SUM(calls),0), COALESCE(SUM(microcents),0) FROM ai_cost WHERE day=? AND home=?",
            params![day, h],
            |r| Ok((r.get(0)?, r.get(1)?)),
        )?,
        None => db.query_row(
            "SELECT COALESCE(SUM(calls),0), COALESCE(SUM(microcents),0) FROM ai_cost WHERE day=?",
            [day],
            |r| Ok((r.get(0)?, r.get(1)?)),
        )?,
    };
    Ok((calls, mc))
}

pub fn at_limit(app: &App, cfg: &Config, home: i64, day: &str) -> Res<bool> {
    let (_, pet_mc) = spent_today(app, Some(home), day)?;
    let (_, all_mc) = spent_today(app, None, day)?;
    Ok(pet_mc >= i64::from(cfg.daily_limit_cents) * 10_000 || all_mc >= i64::from(cfg.global_limit_cents) * 10_000)
}

fn record_cost(app: &App, home: i64, day: &str, in_tok: u64, out_tok: u64, mc: i64) -> Res<()> {
    app.db().execute(
        "INSERT INTO ai_cost(day,home,calls,in_tok,out_tok,microcents) VALUES(?,?,1,?,?,?)
         ON CONFLICT(day,home) DO UPDATE SET calls=calls+1, in_tok=in_tok+excluded.in_tok, out_tok=out_tok+excluded.out_tok, microcents=microcents+excluded.microcents",
        params![day, home, in_tok as i64, out_tok as i64, mc],
    )?;
    Ok(())
}

/// Append a short line to this pet's 30-line memory (kept per home, never shared).
pub fn remember(app: &App, home_id: i64, line: &str) -> Res<()> {
    let clean: String = line.chars().filter(|c| !c.is_control()).take(120).collect();
    if clean.is_empty() {
        return Ok(());
    }
    let home = app.home(home_id)?;
    let mut mem: Vec<String> = home.get("ai_memory")?.and_then(|s| serde_json::from_str(&s).ok()).unwrap_or_default();
    mem.push(clean);
    if mem.len() > MEMORY_CAP {
        mem.drain(0..mem.len() - MEMORY_CAP);
    }
    home.set("ai_memory", Some(&serde_json::to_string(&mem)?))
}

/// Writes down what the model was asked and what it answered.
fn note(app: &App, home_id: i64, prompt: &str, reply: &str) {
    if let Ok(home) = app.home(home_id) {
        home.talked(prompt, reply);
    }
}

/// Ask the configured Director model for a single fixed-list reaction.
/// Returns Ok(None) when AI is off (SV6) or at daily limit (SV8, SV20).
pub async fn ask(app: &App, home_id: i64, event: &str) -> Res<Option<Directive>> {
    let cfg = load(app)?;
    if !cfg.enabled || cfg.endpoint.trim().is_empty() {
        return Ok(None); // SV6: AI off -> zero calls
    }
    let day = app.local(now()).format("%Y-%m-%d").to_string();
    if at_limit(app, &cfg, home_id, &day)? {
        return Ok(None); // SV8, SV20: limit reached
    }
    let client = reqwest::Client::builder().timeout(Duration::from_secs(4)).build()?;
    let prompt = format!(
        "Virtual pet event: {event}. Reply ONLY JSON: {{\"do\":\"none|dance|sit|look|home\",\"emote\":0..12,\"say\":\"<=16 ascii\",\"sfx\":\"none|happy|chat|hello|dance|gift|no\"}}"
    );
    let mut req = client.post(&cfg.endpoint);
    if cfg.provider == "anthropic" {
        if !cfg.api_key.is_empty() {
            req = req.header("x-api-key", &cfg.api_key).header("anthropic-version", "2023-06-01");
        }
        req = req.json(&json!({
            "model": cfg.model,
            "max_tokens": 80,
            "messages": [{"role": "user", "content": prompt}]
        }));
    } else {
        if !cfg.api_key.is_empty() {
            req = req.bearer_auth(&cfg.api_key);
        }
        req = req.json(&json!({
            "model": cfg.model,
            "max_tokens": 80,
            "messages": [{"role": "user", "content": prompt}]
        }));
    }
    let resp = req.send().await?;
    if !resp.status().is_success() {
        return Err(format!("director HTTP {}", resp.status().as_u16()).into());
    }
    let body: Value = resp.json().await?;
    let in_tok = body["usage"]["input_tokens"].as_u64().or_else(|| body["usage"]["prompt_tokens"].as_u64()).unwrap_or(200);
    let out_tok = body["usage"]["output_tokens"].as_u64().or_else(|| body["usage"]["completion_tokens"].as_u64()).unwrap_or(40);
    let mc = cost_microcents(&cfg.model, in_tok, out_tok);
    record_cost(app, home_id, &day, in_tok, out_tok, mc)?;
    let text = body["content"][0]["text"]
        .as_str()
        .or_else(|| body["choices"][0]["message"]["content"].as_str())
        .or_else(|| body["text"].as_str())
        .unwrap_or("");
    note(app, home_id, &prompt, text);
    let Some(dir) = parse_directive(text) else {
        return Ok(None);
    };
    if !dir.say.is_empty() {
        let _ = remember(app, home_id, &format!("{event} -> {}", dir.say));
    }
    app.push(home_id, Push::Send(dir.to_wire()));
    Ok(Some(dir))
}

/// S5.6: Optional AI-written postcard caption (max 1 call per trip, off by default, obeys daily limit).
pub async fn postcard_text(app: &App, home_id: i64, place: &str) -> Res<Option<String>> {
    let cfg = load(app)?;
    if !cfg.enabled || cfg.endpoint.trim().is_empty() {
        return Ok(None);
    }
    let day = app.local(now()).format("%Y-%m-%d").to_string();
    if at_limit(app, &cfg, home_id, &day)? {
        return Ok(None);
    }
    let client = reqwest::Client::builder().timeout(Duration::from_secs(4)).build()?;
    let prompt = format!("Write a cheerful 1-line virtual pet postcard from {place} (<=48 plain ASCII chars, no quotes).");
    let mut req = client.post(&cfg.endpoint);
    if cfg.provider == "anthropic" {
        if !cfg.api_key.is_empty() {
            req = req.header("x-api-key", &cfg.api_key).header("anthropic-version", "2023-06-01");
        }
    } else if !cfg.api_key.is_empty() {
        req = req.bearer_auth(&cfg.api_key);
    }
    let resp = req
        .json(&json!({"model": cfg.model, "max_tokens": 40, "messages": [{"role": "user", "content": prompt}]}))
        .send()
        .await?;
    if !resp.status().is_success() {
        return Err(format!("postcard HTTP {}", resp.status().as_u16()).into());
    }
    let body: Value = resp.json().await?;
    let in_tok = body["usage"]["input_tokens"].as_u64().or_else(|| body["usage"]["prompt_tokens"].as_u64()).unwrap_or(80);
    let out_tok = body["usage"]["output_tokens"].as_u64().or_else(|| body["usage"]["completion_tokens"].as_u64()).unwrap_or(20);
    record_cost(app, home_id, &day, in_tok, out_tok, cost_microcents(&cfg.model, in_tok, out_tok))?;
    let raw = body["content"][0]["text"]
        .as_str()
        .or_else(|| body["choices"][0]["message"]["content"].as_str())
        .or_else(|| body["text"].as_str())
        .unwrap_or("");
    note(app, home_id, &prompt, raw);
    let clean: String = raw.chars().filter(|c| c.is_ascii() && !c.is_control() && *c != '"').take(48).collect::<String>().trim().into();
    if clean.is_empty() {
        return Ok(None);
    }
    app.push(home_id, Push::Send(json!({"type": "card", "text": clean}).to_string()));
    Ok(Some(clean))
}

/// Shared helper to call the configured Brain model for plain text, respecting off-by-default & daily limits.
pub(crate) async fn ask_text(app: &App, home_id: i64, prompt: &str, max_tokens: u32, max_chars: usize) -> Res<Option<String>> {
    ask_text_within(app, home_id, prompt, max_tokens, max_chars, 8).await
}

/// The same, for answers that take longer to write.
pub(crate) async fn ask_text_within(app: &App, home_id: i64, prompt: &str, max_tokens: u32, max_chars: usize, secs: u64) -> Res<Option<String>> {
    let cfg = load(app)?;
    if !cfg.enabled || cfg.endpoint.trim().is_empty() {
        return Ok(None);
    }
    let day = app.local(now()).format("%Y-%m-%d").to_string();
    if at_limit(app, &cfg, home_id, &day)? {
        return Ok(None);
    }
    let client = reqwest::Client::builder().timeout(Duration::from_secs(secs)).build()?;
    let mut req = client.post(&cfg.endpoint);
    if cfg.provider == "anthropic" {
        if !cfg.api_key.is_empty() {
            req = req.header("x-api-key", &cfg.api_key).header("anthropic-version", "2023-06-01");
        }
    } else if !cfg.api_key.is_empty() {
        req = req.bearer_auth(&cfg.api_key);
    }
    let resp = req
        .json(&json!({"model": cfg.model, "max_tokens": max_tokens, "messages": [{"role": "user", "content": prompt}]}))
        .send()
        .await?;
    if !resp.status().is_success() {
        return Err(format!("brain HTTP {}", resp.status().as_u16()).into());
    }
    let body: Value = resp.json().await?;
    let in_tok = body["usage"]["input_tokens"].as_u64().or_else(|| body["usage"]["prompt_tokens"].as_u64()).unwrap_or(180);
    let out_tok = body["usage"]["output_tokens"].as_u64().or_else(|| body["usage"]["completion_tokens"].as_u64()).unwrap_or(60);
    record_cost(app, home_id, &day, in_tok, out_tok, cost_microcents(&cfg.model, in_tok, out_tok))?;
    let raw = body["content"][0]["text"]
        .as_str()
        .or_else(|| body["choices"][0]["message"]["content"].as_str())
        .or_else(|| body["text"].as_str())
        .unwrap_or("");
    note(app, home_id, prompt, raw);
    let clean: String = raw.chars().filter(|c| !c.is_control()).take(max_chars).collect::<String>().trim().into();
    if clean.is_empty() { Ok(None) } else { Ok(Some(clean)) }
}

/// Summarize a pet's life timeline into a warm 2-3 sentence biography.
pub async fn life_summarize(app: &App, home_id: i64, name: &str, digest: &str) -> Res<Option<String>> {
    let prompt = format!(
        "Write a warm, playful 2-3 sentence biography of a virtual pet named {name} based on these life moments: {digest}. Plain text only, under 320 characters."
    );
    ask_text(app, home_id, &prompt, 120, 320).await
}

/// Generate a new reflective/fun moment to add to the pet's lifeline.
pub async fn life_add_moment(app: &App, home_id: i64, name: &str, digest: &str) -> Res<Option<(String, String)>> {
    let prompt = format!(
        "Invent one short, sweet, fun memory for virtual pet {name} inspired by these moments: {digest}. Reply ONLY JSON: {{\"title\":\"<=32 chars\",\"text\":\"<=140 chars\"}}"
    );
    let Some(raw) = ask_text(app, home_id, &prompt, 90, 260).await? else {
        return Ok(None);
    };
    let slice = match (raw.find('{'), raw.rfind('}')) {
        (Some(a), Some(b)) if b > a => &raw[a..=b],
        _ => return Ok(Some(("A fond memory".into(), raw.chars().take(140).collect()))),
    };
    if let Ok(v) = serde_json::from_str::<Value>(slice) {
        let title: String = v["title"].as_str().unwrap_or("A fond memory").chars().filter(|c| !c.is_control()).take(32).collect();
        let text: String = v["text"].as_str().unwrap_or(&raw).chars().filter(|c| !c.is_control()).take(140).collect();
        return Ok(Some((if title.is_empty() { "A fond memory".into() } else { title }, text)));
    }
    Ok(Some(("A fond memory".into(), raw.chars().take(140).collect())))
}

/// Invent a novel, surprising activity or adventure via AI (or return None when Brain is off/at limit).
pub async fn invent_surprise(app: &App, home_id: i64, prompt: &str) -> Res<Option<(String, String, String)>> {
    let p = format!(
        "Invent a fun, novel, surprising activity for a virtual pet inspired by '{prompt}'. Reply ONLY JSON: {{\"title\":\"<=28 chars\",\"say\":\"<=16 ascii\",\"text\":\"<=140 chars\"}}"
    );
    let Some(raw) = ask_text(app, home_id, &p, 100, 260).await? else {
        return Ok(None);
    };
    let slice = match (raw.find('{'), raw.rfind('}')) {
        (Some(a), Some(b)) if b > a => &raw[a..=b],
        _ => return Ok(Some(("Surprise!".into(), "whoa!".into(), raw.chars().take(140).collect()))),
    };
    if let Ok(v) = serde_json::from_str::<Value>(slice) {
        let title: String = v["title"].as_str().unwrap_or("Surprise!").chars().filter(|c| !c.is_control()).take(28).collect();
        let say: String = v["say"].as_str().unwrap_or("whoa!").chars().filter(|c| c.is_ascii() && !c.is_control()).take(16).collect();
        let text: String = v["text"].as_str().unwrap_or(&raw).chars().filter(|c| !c.is_control()).take(140).collect();
        return Ok(Some((title, if say.is_empty() { "whoa!".into() } else { say }, text)));
    }
    Ok(Some(("Surprise!".into(), "whoa!".into(), raw.chars().take(140).collect())))
}

pub(crate) fn section(app: &App) -> String {
    let cfg = load(app).unwrap_or_default();
    let day = app.local(now()).format("%Y-%m-%d").to_string();
    let (calls, all_mc) = spent_today(app, None, &day).unwrap_or((0, 0));
    let dollars = all_mc as f64 / 1_000_000.0;
    let lim_dollars = f64::from(cfg.global_limit_cents) / 100.0;
    let hit = all_mc >= i64::from(cfg.global_limit_cents) * 10_000
        || app.homes().unwrap_or_default().iter().any(|h| at_limit(app, &cfg, h.id, &day).unwrap_or(false));
    let status = if !cfg.enabled {
        r#"<span class="badge">Off</span>"#
    } else if hit {
        r#"<span class="badge badge-danger">At daily limit</span>"#
    } else {
        r#"<span class="badge badge-success">On</span>"#
    };
    let body = format!(
        r#"<div class="card stack"><div><div class="row"><h3>Brain</h3>{status}</div><small>Today: {calls} calls · ${dollars:.4} / ${lim_dollars:.2}</small></div><form method="post" action="/system/brain" class="form">{}{}{}{}{}{}{}{}</form></div>"#,
        choice("Brain", "enabled", cfg.enabled as i64, &[(0, "Off"), (1, "On")]),
        choice("Provider", "provider", if cfg.provider == "openai" { 1 } else { 0 }, &[(0, "Anthropic"), (1, "OpenAI / Local")]),
        field("Endpoint", "endpoint", "url", &format!(r#"value="{}""#, esc(&cfg.endpoint))),
        field("Model", "model", "text", &format!(r#"value="{}""#, esc(&cfg.model))),
        field("API key (leave blank to keep)", "api_key", "password", r#"autocomplete="new-password""#),
        field("Per-pet daily limit (cents)", "daily_limit_cents", "number", &format!(r#"min="0" max="5000" value="{}""#, cfg.daily_limit_cents)),
        field("Total daily limit (cents)", "global_limit_cents", "number", &format!(r#"min="0" max="10000" value="{}""#, cfg.global_limit_cents)),
        button("Save", "primary"),
    );
    body
}

fn render_page(app: &App, said: &str) -> Html<String> {
    crate::system::ai_page(app, said)
}

pub async fn page(_: Admin, State(app): State<App>) -> Html<String> {
    render_page(&app, "")
}

pub async fn set_page(_: Admin, State(app): State<App>, Form(f): Form<std::collections::HashMap<String, String>>) -> Response {
    let get = |k: &str| f.get(k).map(String::as_str).unwrap_or("");
    let mut cfg = load(&app).unwrap_or_default();
    cfg.enabled = get("enabled") == "1";
    cfg.provider = if get("provider") == "1" { "openai".into() } else { "anthropic".into() };
    let ep = get("endpoint").trim();
    if ep.starts_with("http://") || ep.starts_with("https://") {
        cfg.endpoint = ep.into();
    }
    let model = get("model").trim();
    if !model.is_empty() {
        cfg.model = model.chars().take(64).collect();
    }
    let key = get("api_key").trim();
    if !key.is_empty() {
        cfg.api_key = key.into();
    }
    if let Ok(v) = get("daily_limit_cents").parse::<u32>() {
        cfg.daily_limit_cents = v.min(5000);
    }
    if let Ok(v) = get("global_limit_cents").parse::<u32>() {
        cfg.global_limit_cents = v.min(10000);
    }
    let said = match save(&app, &cfg) {
        Ok(()) => alert("success", "Saved."),
        Err(e) => alert("danger", &e.to_string()),
    };
    render_page(&app, &said).into_response()
}
