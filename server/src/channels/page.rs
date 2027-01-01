//! "Telling you" for one pet, and "Channels" for the Hub. Keys go in here and
//! never come out again.

use super::{load, name, send, title, update, Channel, Mail, KINDS};
use crate::app::{hex, random, App, HomeRow};
use crate::html::{esc, icon};
use crate::store::{now, Res};
use crate::system::{alert, button, choice, field, form, hidden, home_page, missing, shared, when, Admin};
use axum::extract::{Form, Path, State};
use axum::response::{Html, IntoResponse, Redirect, Response};
use std::collections::HashMap;

type Fields = Form<HashMap<String, String>>;

const WAYS: [(&str, &str); 7] = [
    ("telegram", "Telegram (bot + photos + chat)"),
    ("email", "Email (Gmail App Password / SMTP)"),
    ("ntfy", "ntfy (phone push + photos)"),
    ("discord", "Discord (webhook + photos)"),
    ("slack", "Slack (incoming webhook)"),
    ("pushover", "Pushover (phone push)"),
    ("webhook", "Webhook / Home Assistant"),
];
/// name, label, host, port, how it is encrypted
const PRESETS: [(&str, &str, &str, u16, &str); 6] = [
    ("gmail", "Gmail", "smtp.gmail.com", 587, "starttls"),
    ("icloud", "iCloud", "smtp.mail.me.com", 587, "starttls"),
    ("fastmail", "Fastmail", "smtp.fastmail.com", 465, "tls"),
    ("yahoo", "Yahoo", "smtp.mail.yahoo.com", 465, "tls"),
    ("resend", "Resend", "smtp.resend.com", 465, "tls"),
    ("custom", "Another", "", 587, "starttls"),
];

fn ticks(on: impl Fn(&str, bool) -> bool) -> String {
    let boxes = KINDS
        .iter()
        .map(|(key, word, default)| {
            let checked = if on(key, *default) { " checked" } else { "" };
            format!(r#"<label><input type="checkbox" name="k_{key}" value="1"{checked}> {word}</label>"#)
        })
        .collect::<String>();
    format!(r#"<div class="ticks">{boxes}</div>"#)
}

fn quiet_fields(from: u32, to: u32) -> String {
    let n = |label, name, v: u32| field(label, name, "number", &format!(r#"min="0" max="23" value="{v}""#));
    let hours = n("Quiet from", "quiet_from", from) + &n("until", "quiet_to", to);
    format!(r#"<div class="row hours">{hours}</div>"#)
}

fn small(action: &str, id: u32, what: &str, word: &str, class: &str) -> String {
    form(action, &(hidden("do", what) + &hidden("id", &id.to_string()) + &button(word, class)))
}

fn card(action: &str, c: &Channel) -> String {
    let id = c.id.to_string();
    let mut s = format!(r#"<div class="card"><h3>{}</h3>"#, title(&c.kind));
    if c.kind == "email" {
        s += &format!("<p>{}</p>", esc(&c.to));
    }
    for chat in &c.chats {
        let who = esc(&chat.name);
        if chat.ok {
            s += &format!(r#"<p><span class="badge badge-success">let in</span> {who}</p>"#);
        } else {
            s += &format!(r#"<p><span class="badge badge-warning">waiting</span> {who}</p>"#);
        }
    }
    if c.kind == "telegram" {
        let code = field("Code he was given", "code", "text", r#"inputmode="numeric" autocomplete="off" required"#);
        s += &form(action, &(hidden("do", "allow") + &hidden("id", &id) + &code + &button("Let in", "secondary")));
    }
    let save = hidden("do", "save") + &hidden("id", &id) + &ticks(|k, _| c.kinds.iter().any(|x| x == k));
    let save = save + &quiet_fields(c.quiet_from, c.quiet_to);
    s += &format!(r#"<form method="post" action="{}" class="row" id="save-{id}">{save}</form>"#, esc(action));
    // Save sits with Test and Remove, though it sends the form above.
    s += &format!(r#"<div class="row"><button class="btn btn-secondary" form="save-{id}">Save</button>"#);
    s += &small(action, c.id, "test", "Test", "secondary");
    s += &small(action, c.id, "remove", "Remove", "danger");
    s + "</div></div>"
}

/// Silence for this pet alone. His "hush" in a chat sets the same thing.
fn hush_card(app: &App, h: &HomeRow, action: &str) -> String {
    let until: i64 = app.get(&format!("hush_until:{}", h.id)).and_then(|v| v.parse().ok()).unwrap_or(0);
    let note = match until {
        i64::MAX => alert("warning", "Silent until you say."),
        u if u > now() => alert("warning", &format!("Silent until {}.", when(app, u))),
        _ => String::new(),
    };
    let lengths = [(0, "Off"), (1, "An hour"), (24, "A day"), (-1, "Until I say")];
    let pick = hidden("do", "hush") + &choice("Silence him", "hours", 0, &lengths) + &button("Set", "secondary");
    format!(r#"<div class="card"><h3>Quiet</h3>{note}{}</div>"#, form(action, &pick))
}

pub(crate) fn tell_tab(app: &App, h: &HomeRow) -> Res<String> {
    let cfg = load(app)?;
    let action = format!("/h/{}/tell", h.slug);
    let mut s = String::from(r#"<div class="cards">"#);
    for c in cfg.channels.iter().filter(|c| c.home == h.id) {
        s += &card(&action, c);
    }
    s += &hush_card(app, h, &action);
    s += "</div>";
    let mut ways = String::from(r#"<label class="field"><span class="label">Channel</span><select class="input" name="kind" id="ch-kind">"#);
    for (key, word) in WAYS {
        ways += &format!(r#"<option value="{key}">{word}</option>"#);
    }
    ways += "</select></label>";
    let add = hidden("do", "add")
        + &ways
        + r#"<small id="ch-tip" class="hint">Telegram: create a bot with @BotFather and paste its token below.</small>"#
        + r#"<div id="ch-key-wrap">"#
        + &field("Token or webhook URL", "key", "password", r#"autocomplete="off" placeholder="123456:ABC...""#)
        + "</div>"
        + r#"<div id="ch-to-wrap" hidden>"#
        + &field("Recipient email address", "to", "email", r#"placeholder="you@gmail.com""#)
        + "</div>"
        + &ticks(|_, default| default)
        + &quiet_fields(22, 8)
        + &button("Add channel", "primary");
    let script = r#"<script>(()=>{const sel=document.getElementById('ch-kind'),kw=document.getElementById('ch-key-wrap'),tw=document.getElementById('ch-to-wrap'),tip=document.getElementById('ch-tip'),inp=kw.querySelector('input');
const T={telegram:['Telegram: create a bot with @BotFather and paste its token.','123456:ABC...'],email:['Email: configure Gmail App Password in System → Channels first.',''],ntfy:['ntfy: a private random topic will be generated automatically — leave blank.',''],discord:['Discord: Channel Settings → Integrations → Webhooks → Copy URL.','https://discord.com/api/webhooks/...'],slack:['Slack: paste your Incoming Webhook URL.','https://hooks.slack.com/services/...'],pushover:['Pushover: enter app_token:user_key separated by a colon.','app_token:user_key'],webhook:['Webhook / Home Assistant: posts JSON {"pet","text"} to your URL.','http://homeassistant.local:8123/api/webhook/...']};
function sync(){const k=sel.value,t=T[k]||['',''];tip.textContent=t[0];inp.placeholder=t[1];kw.hidden=(k==='email'||k==='ntfy');tw.hidden=(k!=='email');}
sel.addEventListener('change',sync);sync();})();</script>"#;
    Ok(s + &format!(r#"<section class="card sys-card"><h3>Add a notification channel</h3><form method="post" action="{}" class="form">{add}</form></section>{script}"#, esc(&action)))
}

fn checked(f: &HashMap<String, String>) -> Vec<String> {
    KINDS.iter().filter(|(k, ..)| f.contains_key(&format!("k_{k}"))).map(|(k, ..)| k.to_string()).collect()
}

fn hour(f: &HashMap<String, String>, k: &str, or: u32) -> u32 {
    f.get(k).and_then(|v| v.parse().ok()).filter(|v| *v < 24).unwrap_or(or)
}

fn new_channel(app: &App, home: i64, f: &HashMap<String, String>) -> Res<String> {
    let get = |k: &str| f.get(k).map_or("", |s| s.trim());
    let kind = get("kind");
    let mut c = Channel {
        home,
        kind: kind.to_string(),
        kinds: checked(f),
        quiet_from: hour(f, "quiet_from", 22),
        quiet_to: hour(f, "quiet_to", 8),
        ..Default::default()
    };
    let mut said = String::from("Added. Press Test to try it.");
    match kind {
        "telegram" => {
            let ok = get("key").contains(':') && get("key").chars().all(|c| c.is_ascii_alphanumeric() || ":_-".contains(c));
            if !ok {
                return Err("that is not a bot token. BotFather gives one that looks like 123456:ABC...".into());
            }
            c.key = get("key").into();
            said = "Added. Write to your bot, then type here the code it answers.".into();
        }
        "ntfy" => {
            c.key = format!("petstick-{}", hex(&random::<16>()?));
            said = format!("Subscribe to this topic in the ntfy app now. It is shown only once: {}", c.key);
        }
        "discord" => {
            if !get("key").starts_with("https://discord.com/api/webhooks/") {
                return Err("a Discord webhook address starts with https://discord.com/api/webhooks/".into());
            }
            c.key = get("key").into();
        }
        "slack" => {
            if !get("key").starts_with("https://hooks.slack.com/") {
                return Err("a Slack webhook address starts with https://hooks.slack.com/".into());
            }
            c.key = get("key").into();
        }
        "pushover" => {
            let k = get("key");
            if !k.contains(':') || k.len() < 10 {
                return Err("enter Pushover as app_token:user_key".into());
            }
            c.key = k.into();
        }
        "webhook" => {
            let k = get("key");
            if !k.starts_with("http://") && !k.starts_with("https://") {
                return Err("a webhook address starts with http:// or https://".into());
            }
            c.key = k.into();
        }
        "email" => {
            if get("to").parse::<lettre::Address>().is_err() {
                return Err("type the email address to write to".into());
            }
            c.to = get("to").into();
            if load(app)?.mail.host.is_empty() {
                said = "Added. Now set the mail account in System, under Channels.".into();
            }
        }
        _ => return Err("choose how to be told".into()),
    }
    update(app, |cfg| cfg.add(c))?;
    Ok(said)
}

async fn act(app: &App, h: &HomeRow, f: &HashMap<String, String>) -> Res<String> {
    let get = |k: &str| f.get(k).map_or("", |s| s.trim());
    let what = get("do");
    if what == "add" {
        return new_channel(app, h.id, f);
    }
    if what == "hush" {
        let until = match get("hours").parse::<i64>()? {
            n if n < 0 => i64::MAX,
            0 => 0,
            n => now() + n.min(24 * 30) * 3600,
        };
        app.set(&format!("hush_until:{}", h.id), Some(&until.to_string()))?;
        return Ok("Saved.".into());
    }
    let id: u32 = get("id").parse()?;
    let cfg = load(app)?;
    let c = cfg.channel(id).filter(|c| c.home == h.id).ok_or("that channel is not here")?.clone();
    match what {
        "save" => {
            update(app, |cfg| {
                if let Some(c) = cfg.channels.iter_mut().find(|c| c.id == id) {
                    c.kinds = checked(f);
                    c.quiet_from = hour(f, "quiet_from", c.quiet_from);
                    c.quiet_to = hour(f, "quiet_to", c.quiet_to);
                }
            })?;
            Ok("Saved.".into())
        }
        "remove" => {
            update(app, |cfg| cfg.channels.retain(|c| c.id != id))?;
            Ok("Removed.".into())
        }
        "allow" => {
            let code = get("code");
            let found = update(app, |cfg| {
                let c = cfg.channels.iter_mut().find(|c| c.id == id)?;
                let chat = c.chats.iter_mut().find(|x| !x.ok && x.code == code)?;
                chat.ok = true;
                chat.code.clear();
                Some(chat.name.clone())
            })?;
            Ok(format!("{} is let in.", found.ok_or("no one was given that code")?))
        }
        "test" => {
            let chats: Vec<i64> = match c.kind.as_str() {
                "telegram" => c.chats.iter().filter(|x| x.ok).map(|x| x.id).collect(),
                _ => vec![0],
            };
            if chats.is_empty() {
                return Err("let someone in first".into());
            }
            let who = name(app, h.id);
            for chat in chats {
                send::send(&cfg, &c, chat, &who, &format!("A test from {who}."), None)
                    .await
                    .map_err(|e| cfg.scrub(format!("{}: {e}", title(&c.kind))))?;
            }
            Ok("Sent. Look for it.".into())
        }
        _ => Err("nothing to do".into()),
    }
}

pub(crate) async fn tell(_: Admin, State(app): State<App>, Path(slug): Path<String>, Form(f): Fields) -> Response {
    let Some(h) = app.by_slug(&slug) else { return missing() };
    let above = match act(&app, &h, &f).await {
        Ok(said) => alert("success", &said),
        Err(e) => alert("danger", &e.to_string()),
    };
    home_page(&app, &h, "messages", "", &above)
}

// ---- the Hub's share: the mail account and the ntfy server ----

fn system_page(app: &App, above: &str) -> Html<String> {
    let cfg = load(app).unwrap_or_default();
    let mut s = above.to_string();
    let missing = super::lost(app, &cfg);
    if !missing.is_empty() {
        s += &alert("warning", &format!("Keys are not in backups. Add these again on each pet's page: {}.", missing.join(", ")));
    }
    let m = &cfg.mail;
    let mut presets = String::from(r#"<label class="field"><span class="label">Service</span><select class="input" name="preset" onchange="this.form.querySelector('details').open=this.value==='custom'">"#);
    for (key, word, ..) in PRESETS {
        let sel = if key == m.preset { " selected" } else { "" };
        presets += &format!(r#"<option value="{key}"{sel}>{word}</option>"#);
    }
    presets += "</select></label>";
    let kept = |v: &str| if v.is_empty() { "" } else { r#"placeholder="saved (leave blank to keep)""# };
    let text = |label, name, v: &str| field(label, name, "text", &format!(r#"value="{}" autocomplete="off""#, esc(v)));

    let info = format!(
        r#"<a class="btn btn-ghost icon-btn" href="https://myaccount.google.com/apppasswords" target="_blank" rel="noopener" title="Gmail needs a 16-letter App Password, not your own. Make one here." aria-label="Make a Gmail App Password">{}</a>"#,
        icon("info")
    );
    let open = if m.preset == "custom" { " open" } else { "" };
    let account = format!(
        r#"{}{presets}{}{}<details{open}><summary class="btn btn-ghost">More</summary><div class="form">{}{}{}</div></details>{}"#,
        hidden("do", "keys"),
        text("Email", "user", &m.user),
        field("Password", "password", "password", &format!(r#"autocomplete="new-password" {}"#, kept(&m.password))),
        text("From, if not the email", "from", &m.from),
        text("SMTP host", "host", &m.host),
        field("SMTP port", "port", "number", &format!(r#"value="{}""#, if m.port == 0 { 587 } else { m.port })),
        button("Save", "primary"),
    );
    let ntfy = hidden("do", "keys")
        + &text("Server", "server", &cfg.ntfy.server)
        + &field("Token, if it asks", "token", "password", &format!(r#"autocomplete="new-password" {}"#, kept(&cfg.ntfy.token)))
        + &button("Save", "secondary");

    let about = crate::html::info("Taken out of anything a pet posts. Your town becomes \"the island\".");
    let privacy = crate::social::privacy_form(app).unwrap_or_else(|e| alert("danger", &e.to_string()));
    s += &format!(
        r#"<div class="sys-grid">
  <section class="card sys-card"><div class="row sys-head"><h3>Mail</h3>{info}</div><form method="post" action="/system/channels" class="form">{account}</form></section>
  <section class="card sys-card"><h3>ntfy</h3><form method="post" action="/system/channels" class="form">{ntfy}</form></section>
  <section class="card sys-card"><div class="row sys-head"><h3>Privacy filter</h3>{about}</div>{privacy}</section>
</div>"#
    );
    shared("channels", &s)
}

pub(crate) async fn system(_: Admin, State(app): State<App>) -> Html<String> {
    system_page(&app, "")
}

fn set_shared(app: &App, f: &HashMap<String, String>) -> Res<()> {
    let get = |k: &str| f.get(k).map_or("", |s| s.trim());
    // the mail form and the ntfy form each send only their own fields
    let mail = match f.contains_key("preset") {
        false => None,
        true => {
            let preset = PRESETS.iter().find(|p| p.0 == get("preset")).ok_or("choose a mail service")?;
            let (host, port, tls) = match preset.0 {
                "custom" => {
                    let port = get("port").parse().unwrap_or(587);
                    (get("host").to_string(), port, if port == 465 { "tls" } else { "starttls" })
                }
                _ => (preset.2.to_string(), preset.3, preset.4),
            };
            Some((preset.0, host, port, tls))
        }
    };
    let server = get("server").trim_end_matches('/');
    if !server.is_empty() && !server.starts_with("https://") && !server.starts_with("http://") {
        return Err("the ntfy server is a web address".into());
    }
    update(app, |cfg| {
        if let Some((preset, host, port, tls)) = mail {
            let password = match get("password") {
                "" => std::mem::take(&mut cfg.mail.password),
                // Gmail App Passwords are often pasted with spaces ("abcd efgh ijkl mnop")
                p if preset == "gmail" => p.chars().filter(|c| !c.is_whitespace()).collect(),
                p => p.to_string(),
            };
            cfg.mail = Mail { preset: preset.into(), host, port, tls: tls.into(), user: get("user").into(), password, from: get("from").into() };
        }
        if !server.is_empty() {
            cfg.ntfy.server = server.into();
        }
        if !get("token").is_empty() {
            cfg.ntfy.token = get("token").into();
        }
    })
}

pub(crate) async fn set_system(_: Admin, State(app): State<App>, Form(f): Fields) -> Response {
    let done = match f.get("do").map(String::as_str) {
        Some("privacy") => crate::social::set_privacy(&app, &f),
        _ => set_shared(&app, &f),
    };
    match done {
        Ok(()) => Redirect::to("/system/channels").into_response(),
        Err(e) => system_page(&app, &alert("danger", &e.to_string())).into_response(),
    }
}
