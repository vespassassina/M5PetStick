//! Sprint 23: out in the world — Instagram (off / ask me / on its own) and Reddit drafts.
//! Every outgoing post passes through a tested privacy filter (`sanitize`) — never relies on AI.
//! Keys live in `social.json` (0600, out of backups, never shown on any page).

use crate::app::{App, HomeRow};
use crate::html::esc;
use crate::store::{now, Res};
use crate::system::{alert, button, choice, field, hidden, home_page, missing, Admin};
use axum::extract::{Form, Path, State};
use axum::response::{IntoResponse, Response};
use serde::{Deserialize, Serialize};
use serde_json::Value;
use std::collections::HashMap;
use std::io::Write;
use std::os::unix::fs::OpenOptionsExt;
use std::time::Duration;

const IG_DAILY_LIMIT: usize = 3;

#[derive(Clone, Default, Serialize, Deserialize)]
#[serde(default)]
pub struct Privacy {
    pub owner_name: String,
    pub home_town: String,
    pub address: String,
    pub wifi: String,
    pub work: String, // comma-separated work/project words to strip
}

#[derive(Clone, Serialize, Deserialize)]
#[serde(default)]
pub struct PetSocial {
    pub home: i64,
    pub ig_mode: String,          // "off" | "ask" | "auto"
    pub ig_user_id: String,
    pub ig_token: String,         // secret, never shown
    pub ig_api: String,           // default https://graph.facebook.com/v22.0 (overridable in tests)
    pub reddit_mode: String,      // "off" | "ask"
    pub ig_day: String,
    pub ig_sent_today: usize,
}

impl Default for PetSocial {
    fn default() -> Self {
        Self {
            home: 0,
            ig_mode: "off".into(),
            ig_user_id: String::new(),
            ig_token: String::new(),
            ig_api: "https://graph.facebook.com/v22.0".into(),
            reddit_mode: "off".into(),
            ig_day: String::new(),
            ig_sent_today: 0,
        }
    }
}

#[derive(Clone, Default, Serialize, Deserialize)]
#[serde(default)]
pub struct Draft {
    pub id: u64,
    pub home: i64,
    pub platform: String, // "instagram" | "reddit"
    pub title: String,
    pub text: String,
    pub picture_id: i64,
    pub ai_made: bool,
    pub at: i64,
}

#[derive(Clone, Default, Serialize, Deserialize)]
#[serde(default)]
pub struct Config {
    pub privacy: Privacy,
    pub pets: Vec<PetSocial>,
    pub drafts: Vec<Draft>,
    pub next_id: u64,
}

impl Config {
    pub fn pet(&self, home: i64) -> PetSocial {
        self.pets.iter().find(|p| p.home == home).cloned().unwrap_or(PetSocial { home, ..Default::default() })
    }
    pub fn pet_mut(&mut self, home: i64) -> &mut PetSocial {
        if let Some(i) = self.pets.iter().position(|p| p.home == home) {
            return &mut self.pets[i];
        }
        self.pets.push(PetSocial { home, ..Default::default() });
        self.pets.last_mut().unwrap()
    }
}

pub fn load(app: &App) -> Res<Config> {
    match std::fs::read(app.dir().join("social.json")) {
        Ok(b) => Ok(serde_json::from_slice(&b)?),
        Err(e) if e.kind() == std::io::ErrorKind::NotFound => Ok(Config::default()),
        Err(e) => Err(e.into()),
    }
}

pub fn save(app: &App, cfg: &Config) -> Res<()> {
    let tmp = app.dir().join("social.json.new");
    let _ = std::fs::remove_file(&tmp);
    let mut f = std::fs::OpenOptions::new().write(true).create_new(true).mode(0o600).open(&tmp)?;
    f.write_all(&serde_json::to_vec_pretty(cfg)?)?;
    f.sync_all()?;
    std::fs::rename(&tmp, app.dir().join("social.json"))?;
    Ok(())
}

/// Case-insensitive substring replacement.
fn replace_ci(haystack: &str, needle: &str, with: &str) -> String {
    let n = needle.trim();
    if n.len() < 2 {
        return haystack.to_string();
    }
    let lower_h = haystack.to_lowercase();
    let lower_n = n.to_lowercase();
    let mut out = String::with_capacity(haystack.len());
    let mut i = 0;
    while let Some(pos) = lower_h[i..].find(&lower_n) {
        out.push_str(&haystack[i..i + pos]);
        out.push_str(with);
        i += pos + n.len();
    }
    out.push_str(&haystack[i..]);
    out
}

/// Deterministic privacy filter (SV15): strips owner name, address, Wi-Fi, work terms,
/// emails, IPs, URLs, schedules, and replaces home town with "the island".
pub fn sanitize(input: &str, p: &Privacy) -> String {
    let mut s = input.chars().filter(|c| !c.is_control() || *c == ' ' || *c == '\n').collect::<String>();
    // Replace home town with "the island"
    if !p.home_town.trim().is_empty() {
        s = replace_ci(&s, &p.home_town, "the island");
    }
    // Strip owner name, address, wifi, and comma-separated work words
    for secret in [&p.owner_name, &p.address, &p.wifi] {
        for part in secret.split([',', ';']).map(str::trim).filter(|x| x.len() >= 2) {
            s = replace_ci(&s, part, "");
        }
    }
    for word in p.work.split([',', ';']).map(str::trim).filter(|x| x.len() >= 2) {
        s = replace_ci(&s, word, "");
    }
    // Built-in sensitive terms: never leak Claude, AgentChan, Wi-Fi, LAN hosts, or credentials
    for fixed in ["claude", "agentchan", "wi-fi", "wifi", "ssid", "password", "localhost", ".local", ".home", "docker"] {
        s = replace_ci(&s, fixed, "");
    }
    // Token-level filter: strip emails, URLs, IPv4 addresses, phone numbers, and HH:MM clock times
    let clean_words: Vec<&str> = s
        .split_whitespace()
        .filter(|w| {
            let trimmed = w.trim_matches(|c: char| !c.is_alphanumeric() && c != '@' && c != ':' && c != '.' && c != '/');
            if trimmed.contains('@') || trimmed.starts_with("http://") || trimmed.starts_with("https://") {
                return false;
            }
            // IPv4 check (e.g. 192.168.1.10)
            let dots: Vec<&str> = trimmed.split('.').collect();
            if dots.len() == 4 && dots.iter().all(|d| !d.is_empty() && d.chars().all(|c| c.is_ascii_digit())) {
                return false;
            }
            // HH:MM time check
            if let Some((a, b)) = trimmed.split_once(':') {
                if (1..=2).contains(&a.len()) && b.len() == 2 && a.chars().all(|c| c.is_ascii_digit()) && b.chars().all(|c| c.is_ascii_digit()) {
                    return false;
                }
            }
            // Long digit sequence (phone / postal code >= 6 digits)
            if trimmed.chars().filter(|c| c.is_ascii_digit()).count() >= 6 {
                return false;
            }
            true
        })
        .collect();
    clean_words.join(" ")
}

/// Queue a filtered draft for a pet (Instagram or Reddit). Never sends anything when mode == "off".
pub fn make_draft(app: &App, home_id: i64, platform: &str, title: &str, raw_text: &str, picture_id: i64, ai_made: bool) -> Res<Option<Draft>> {
    let mut cfg = load(app)?;
    let ps = cfg.pet(home_id);
    let mode = if platform == "instagram" { ps.ig_mode.as_str() } else { ps.reddit_mode.as_str() };
    if mode == "off" {
        return Ok(None); // SV14: off -> nothing created or sent
    }
    let clean_title = sanitize(title, &cfg.privacy);
    let clean_text = sanitize(raw_text, &cfg.privacy);
    if clean_text.is_empty() {
        return Ok(None);
    }
    cfg.next_id += 1;
    let d = Draft {
        id: cfg.next_id,
        home: home_id,
        platform: platform.into(),
        title: clean_title,
        text: clean_text,
        picture_id,
        ai_made,
        at: now(),
    };
    cfg.drafts.push(d.clone());
    save(app, &cfg)?;
    Ok(Some(d))
}

/// Publish an approved Instagram draft (or auto-post when ig_mode == "auto").
/// Enforces SV14 (never publishes if off, or if ask-mode without explicit approval) and 3/day cap.
pub async fn publish_instagram(app: &App, home_id: i64, draft_id: u64, approved: bool) -> Res<bool> {
    let mut cfg = load(app)?;
    let ps = cfg.pet(home_id);
    if ps.ig_mode == "off" || (ps.ig_mode == "ask" && !approved) {
        return Ok(false); // SV14
    }
    let day = app.local(now()).format("%Y-%m-%d").to_string();
    let sent_today = if ps.ig_day == day { ps.ig_sent_today } else { 0 };
    if sent_today >= IG_DAILY_LIMIT {
        return Err("Instagram daily limit (3) reached".into());
    }
    let Some(idx) = cfg.drafts.iter().position(|d| d.id == draft_id && d.home == home_id && d.platform == "instagram") else {
        return Ok(false);
    };
    let draft = cfg.drafts[idx].clone();
    if ps.ig_user_id.is_empty() || ps.ig_token.is_empty() {
        return Err("Instagram account ID or token missing".into());
    }
    let base_url = app
        .get("public_url")
        .or_else(|| std::env::var("PUBLIC_URL").ok())
        .unwrap_or_default();
    let base_url = base_url.trim().trim_end_matches('/');
    let slug = app.row(home_id)?.slug;
    let image_url = format!("{base_url}/p/{slug}/pic/{}.png", draft.picture_id.max(1));
    let caption = if draft.ai_made {
        format!("{} (AI-assisted virtual pet)", draft.text)
    } else {
        draft.text.clone()
    };
    let client = reqwest::Client::builder().timeout(Duration::from_secs(15)).build()?;
    let api = ps.ig_api.trim_end_matches('/');
    // Step 1: create media container
    let create = client
        .post(format!("{api}/{}/media", ps.ig_user_id))
        .form(&[("image_url", image_url.as_str()), ("caption", caption.as_str()), ("access_token", ps.ig_token.as_str())])
        .send()
        .await?;
    if !create.status().is_success() {
        return Err(format!("Instagram media HTTP {}", create.status().as_u16()).into());
    }
    let body: Value = create.json().await?;
    let creation_id = body["id"].as_str().ok_or("Instagram did not return a creation id")?;
    // Step 2: publish media container
    let pub_resp = client
        .post(format!("{api}/{}/media_publish", ps.ig_user_id))
        .form(&[("creation_id", creation_id), ("access_token", ps.ig_token.as_str())])
        .send()
        .await?;
    if !pub_resp.status().is_success() {
        return Err(format!("Instagram publish HTTP {}", pub_resp.status().as_u16()).into());
    }
    cfg.drafts.remove(idx);
    let ps_mut = cfg.pet_mut(home_id);
    if ps_mut.ig_day != day {
        ps_mut.ig_day = day;
        ps_mut.ig_sent_today = 0;
    }
    ps_mut.ig_sent_today += 1;
    save(app, &cfg)?;
    Ok(true)
}

pub(crate) fn tab_html(app: &App, h: &HomeRow) -> Res<String> {
    let cfg = load(app)?;
    let ps = cfg.pet(h.id);
    let base = format!("/h/{}/social", h.slug);
    let day = app.local(now()).format("%Y-%m-%d").to_string();
    let count = if ps.ig_day == day { ps.ig_sent_today } else { 0 };
    let ig_val = match ps.ig_mode.as_str() {
        "ask" => 1,
        "auto" => 2,
        _ => 0,
    };
    let rd_val = if ps.reddit_mode == "ask" { 1 } else { 0 };

    let mut drafts_html = String::new();
    for d in cfg.drafts.iter().filter(|d| d.home == h.id) {
        let copy_btn = if d.platform == "reddit" {
            r#"<button class="btn btn-secondary" type="button" onclick="navigator.clipboard?.writeText(this.closest('.card').querySelector('p').textContent)">Copy</button>"#
        } else {
            ""
        };
        let pub_btn = if d.platform == "instagram" {
            format!(
                r#"<form method="post" action="{base}">{}{}{}</form>"#,
                hidden("do", "publish"),
                hidden("id", &d.id.to_string()),
                button("Publish", "primary")
            )
        } else {
            String::new()
        };
        let drop_btn = format!(
            r#"<form method="post" action="{base}">{}{}{}</form>"#,
            hidden("do", "discard"),
            hidden("id", &d.id.to_string()),
            button("Discard", "secondary")
        );
        drafts_html.push_str(&format!(
            r#"<article class="card"><div class="row"><span class="badge badge-accent">{}</span><h4>{}</h4></div><p>{}</p><div class="row">{copy_btn}{pub_btn}{drop_btn}</div></article>"#,
            esc(&d.platform),
            esc(&d.title),
            esc(&d.text),
        ));
    }

    Ok(format!(
        r#"<form method="post" action="{base}" class="form card"><h3>Instagram ({count}/{IG_DAILY_LIMIT} today)</h3>{}{}{}{}{}</form>
<form method="post" action="{base}" class="form card"><h3>Reddit (drafts only)</h3>{}{}{}</form>
<form method="post" action="{base}" class="form card"><h3>Privacy filter</h3><small>Never leaves the house; your town becomes "the island".</small>{}{}{}{}{}{}{}</form>
<div class="feed">{drafts_html}</div>"#,
        hidden("do", "ig"),
        choice("Instagram", "ig_mode", ig_val, &[(0, "Off"), (1, "Ask me"), (2, "On its own")]),
        field("Account ID", "ig_user_id", "text", &format!(r#"value="{}""#, esc(&ps.ig_user_id))),
        field("Access token (blank to keep)", "ig_token", "password", r#"autocomplete="new-password""#),
        button("Save", "primary"),
        hidden("do", "reddit"),
        choice("Reddit", "reddit_mode", rd_val, &[(0, "Off"), (1, "Drafts")]),
        button("Save", "secondary"),
        hidden("do", "privacy"),
        field("Your name", "owner_name", "text", &format!(r#"value="{}""#, esc(&cfg.privacy.owner_name))),
        field("Your town", "home_town", "text", &format!(r#"value="{}""#, esc(&cfg.privacy.home_town))),
        field("Address", "address", "text", &format!(r#"value="{}""#, esc(&cfg.privacy.address))),
        field("Wi-Fi name", "wifi", "text", &format!(r#"value="{}""#, esc(&cfg.privacy.wifi))),
        field("Work words (comma-separated)", "work", "text", &format!(r#"value="{}""#, esc(&cfg.privacy.work))),
        button("Save filter", "secondary"),
    ))
}

pub async fn act(_: Admin, State(app): State<App>, Path(slug): Path<String>, Form(f): Form<HashMap<String, String>>) -> Response {
    let Some(h) = app.by_slug(&slug) else { return missing() };
    let get = |k: &str| f.get(k).map(String::as_str).unwrap_or("");
    let res: Res<String> = match get("do") {
        "ig" => (|| {
            let mut cfg = load(&app)?;
            let ps = cfg.pet_mut(h.id);
            ps.ig_mode = match get("ig_mode") {
                "1" => "ask",
                "2" => "auto",
                _ => "off",
            }
            .into();
            ps.ig_user_id = get("ig_user_id").trim().chars().take(64).collect();
            let tok = get("ig_token").trim();
            if !tok.is_empty() {
                ps.ig_token = tok.into();
            }
            save(&app, &cfg)?;
            Ok(alert("success", "Saved."))
        })(),
        "reddit" => (|| {
            let mut cfg = load(&app)?;
            cfg.pet_mut(h.id).reddit_mode = if get("reddit_mode") == "1" { "ask" } else { "off" }.into();
            save(&app, &cfg)?;
            Ok(alert("success", "Saved."))
        })(),
        "privacy" => (|| {
            let mut cfg = load(&app)?;
            cfg.privacy.owner_name = get("owner_name").trim().chars().take(64).collect();
            cfg.privacy.home_town = get("home_town").trim().chars().take(64).collect();
            cfg.privacy.address = get("address").trim().chars().take(120).collect();
            cfg.privacy.wifi = get("wifi").trim().chars().take(64).collect();
            cfg.privacy.work = get("work").trim().chars().take(200).collect();
            save(&app, &cfg)?;
            Ok(alert("success", "Privacy filter saved."))
        })(),
        "publish" => match get("id").parse::<u64>() {
            Ok(id) => match publish_instagram(&app, h.id, id, true).await {
                Ok(true) => Ok(alert("success", "Published.")),
                Ok(false) => Ok(alert("warning", "Nothing published.")),
                Err(e) => Err(e),
            },
            Err(_) => Err("which draft?".into()),
        },
        "discard" => (|| {
            let id = get("id").parse::<u64>().map_err(|_| "which draft?")?;
            let mut cfg = load(&app)?;
            cfg.drafts.retain(|d| !(d.id == id && d.home == h.id));
            save(&app, &cfg)?;
            Ok(alert("success", "Discarded."))
        })(),
        _ => Err("unknown action".into()),
    };
    let above = res.unwrap_or_else(|e| alert("danger", &e.to_string()));
    home_page(&app, &h, "social", "", &above).into_response()
}
