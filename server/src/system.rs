//! Everything behind the cog: all of it needs the password.

use crate::agent;
use crate::discover;
use crate::app::{hex, random, App, HomeRow};
use crate::html::{esc, icon, icon_link, page};
use crate::pages::dot;
use crate::store::{now, Home, Res};
use axum::body::Body;
use axum::extract::{Form, FromRequestParts, Path, Query, State};
use axum::http::{header, request::Parts, HeaderMap, StatusCode};
use axum::response::{Html, IntoResponse, Redirect, Response};
use futures_util::stream;
use std::collections::HashMap;
use tokio::io::AsyncReadExt;

type Fields = Form<HashMap<String, String>>;

pub(crate) fn session(h: &HeaderMap) -> Option<&str> {
    h.get(header::COOKIE)?.to_str().ok()?.split(';').find_map(|c| c.trim().strip_prefix("s="))
}

/// In a handler's arguments, this is the lock on the door.
pub struct Admin;

impl FromRequestParts<App> for Admin {
    type Rejection = Redirect;

    async fn from_request_parts(parts: &mut Parts, app: &App) -> Result<Self, Redirect> {
        match session(&parts.headers) {
            Some(s) if app.logged_in(s) => Ok(Admin),
            _ => Err(Redirect::to("/login")),
        }
    }
}

pub(crate) fn button(word: &str, class: &str) -> String {
    format!(r#"<button class="btn btn-{class}">{word}</button>"#)
}

pub(crate) fn hidden(name: &str, value: &str) -> String {
    format!(r#"<input type="hidden" name="{name}" value="{}">"#, esc(value))
}

pub(crate) fn form(action: &str, inside: &str) -> String {
    format!(r#"<form method="post" action="{}" class="row">{inside}</form>"#, esc(action))
}

pub(crate) fn field(label: &str, name: &str, kind: &str, more: &str) -> String {
    format!(r#"<label class="field"><span class="label">{label}</span><input class="input" type="{kind}" name="{name}" {more}></label>"#)
}

pub(crate) fn choice(label: &str, name: &str, now: i64, options: &[(i64, &str)]) -> String {
    let mut s = format!(r#"<label class="field"><span class="label">{label}</span><select class="input" name="{name}">"#);
    for (v, word) in options {
        let sel = if *v == now { " selected" } else { "" };
        s.push_str(&format!(r#"<option value="{v}"{sel}>{word}</option>"#));
    }
    s + "</select></label>"
}

pub(crate) fn alert(kind: &str, words: &str) -> String {
    format!(r#"<div class="alert alert-{kind}">{}</div>"#, esc(words))
}

pub(crate) fn tabs(base: &str, here: &str, all: &[(&str, &str, &str)]) -> String {
    let mut s = String::from(r#"<div class="tabs sys-tabs">"#);
    for (key, href, word) in all {
        let mark = if *key == here { " aria-current=\"page\"" } else { "" };
        s.push_str(&format!(r#"<a class="btn btn-ghost" href="{base}{href}"{mark}>{word}</a>"#));
    }
    s + "</div>"
}

pub(crate) fn shared(here: &str, body: &str) -> Html<String> {
    let t = tabs("/system", here, &[("homes", "", "Homes"), ("basics", "/basics", "Basics"), ("brain", "/brain", "Brain"), ("speech", "/speech", "Speech"), ("server", "/server", "Server"), ("channels", "/channels", "Channels")]);
    let out = form("/logout", &format!(r#"<button class="btn btn-ghost" title="Lock" aria-label="Lock">{}</button>"#, icon("out")));
    page("System", &out, &(t + body))
}

pub(crate) fn when(app: &App, at: i64) -> String {
    app.local(at).format("%Y-%m-%d %H:%M").to_string()
}

// ---- the door ----

pub async fn login_page(State(app): State<App>, Query(q): Query<HashMap<String, String>>) -> Html<String> {
    let first = !app.has_password();
    let (label, auto, word) = if first {
        ("Choose a password (8 or more)", r#"autocomplete="new-password" minlength="8""#, "Set")
    } else {
        ("Password", r#"autocomplete="current-password""#, "Open")
    };
    let wrong = if q.contains_key("wrong") { alert("danger", "Not that. After ten tries, wait a minute.") } else { String::new() };
    page(
        "System",
        "",
        &format!(
            r#"{wrong}<form method="post" action="/login" class="form">{}{}</form>"#,
            field(label, "password", "password", &format!("required autofocus {auto}")),
            button(word, "primary"),
        ),
    )
}

pub async fn login(State(app): State<App>, Form(f): Fields) -> Response {
    let password = f.get("password").map(String::as_str).unwrap_or("");
    match app.login(password) {
        Some(s) => {
            let cookie = format!("s={s}; Path=/; HttpOnly; SameSite=Strict; Max-Age=2592000");
            ([(header::SET_COOKIE, cookie)], Redirect::to("/system")).into_response()
        }
        None => Redirect::to("/login?wrong=1").into_response(),
    }
}

pub async fn logout(State(app): State<App>, h: HeaderMap) -> Redirect {
    if let Some(s) = session(&h) {
        app.logout(s);
    }
    Redirect::to("/")
}

// ---- pairing ----

fn code_card(app: &App, home: Option<i64>) -> String {
    match app.new_code(home) {
        Ok(c) => format!(
            r#"<div class="card"><p>Type this in the stick's setup page, with this server's address. Good for 10 minutes, once.</p><div class="code" data-code>{c}</div></div>"#
        ),
        Err(e) => alert("danger", &e.to_string()),
    }
}

pub async fn add(_: Admin) -> Html<String> {
    page("Add a pet", "", &form("/add", &button("Make a code", "primary")))
}

pub async fn add_code(_: Admin, State(app): State<App>) -> Html<String> {
    page("Add a pet", "", &code_card(&app, None))
}

// ---- shared ----

pub async fn homes(_: Admin, State(app): State<App>) -> Html<String> {
    let mut rows = String::new();
    for h in app.homes().unwrap_or_default() {
        let badge = |w: &str| format!(r#"<span class="badge">{w}</span>"#);
        let state = if h.aside { badge("put aside") } else if h.hidden { badge("hidden") } else { String::new() };
        let seen = if h.seen > 0 { when(&app, h.seen) } else { "never".into() };
        rows.push_str(&format!(
            r#"<div class="row sys-row">
  <div class="row">{} <b>{}</b> {state} <small class="hint">Last seen: {seen}</small></div>
  <div class="row"><a class="btn btn-ghost" href="/p/{slug}">View Blog</a><a class="btn btn-primary" href="/h/{slug}">Manage →</a></div>
</div>"#,
            dot(&app, &h),
            esc(&h.slug),
            slug = esc(&h.slug),
        ));
    }
    if rows.is_empty() {
        rows.push_str(r#"<small class="hint">No sticks paired yet. Click Add a pet to pair your first M5StickC Plus2.</small>"#);
    }
    shared(
        "homes",
        &format!(
            r#"<section class="card sys-card"><div class="row sys-row"><h3>Your Pets</h3>{}</div>{rows}</section>"#,
            icon_link("/add", "plus", "Add a pet")
        ),
    )
}

fn basics_page(app: &App, said: &str) -> Html<String> {
    let linked = match agent::address(app) {
        Some(url) => {
            let (tone, word) = if agent::connected(app) { ("success", "Level 5 · connected") } else { ("warning", "not reachable") };
            format!(
                r#"<div class="row sys-row"><div class="row"><span class="badge badge-{tone}">{word}</span><code>{}</code></div>{}</div>"#,
                esc(&url),
                form("/system/basics", &format!(r#"<input type="hidden" name="forget" value="1">{}"#, button("Disconnect", "secondary")))
            )
        }
        None => r#"<div class="row"><span class="badge badge-accent">Standalone</span><small class="hint">No AgentChan needed. Pair one below only for Level 5 (memory, push-to-talk &amp; control).</small></div>"#.into(),
    };
    let find = form(
        "/system/basics",
        &format!("{}{}", choice("Auto-discover new sticks", "find", discover::finds(app) as i64, &[(1, "On"), (0, "Off")]), button("Save", "secondary")),
    );
    let url = app.get("public_url").unwrap_or_default();
    let web = form(
        "/system/basics",
        &format!(
            "{}{}",
            field("Public Hub URL", "public_url", "url", &format!(r#"value="{}" placeholder="http://petstick.local:8095""#, esc(&url))),
            button("Save", "secondary"),
        ),
    );
    let bday = app.get("owner_bday").unwrap_or_default();
    let birthday = form(
        "/system/basics",
        &format!(
            "{}{}",
            field("Your birthday (MM-DD)", "owner_bday", "text", &format!(r#"value="{}" placeholder="05-14" pattern="[0-1][0-9]-[0-3][0-9]""#, esc(&bday))),
            button("Save", "secondary"),
        ),
    );
    let body = format!(
        r#"{said}<div class="sys-grid">
  <section class="card sys-card"><h3>AgentChan (Optional · Level 5)</h3>{linked}<small class="hint">1. In AgentChan, open Pairing and copy its address &amp; 8-character code.<br>2. Paste both below (spaces or dashes are formatted automatically).</small><form method="post" action="/system/basics" class="form">{}{}{}</form></section>
  <section class="card sys-card"><h3>Website &amp; Notifications Link</h3><small class="hint">Added as a clickable deep link inside your pet's notifications and postcards.</small>{web}</section>
  <section class="card sys-card"><h3>Sticks &amp; Discovery</h3><small class="hint">A stick on your Wi-Fi with no server of its own moves in automatically.</small>{find}</section>
  <section class="card sys-card"><h3>Owner Birthday</h3><small class="hint">So your pet remembers and celebrates with you.</small>{birthday}</section>
  <section class="card sys-card"><h3>Hub Password</h3><small class="hint">Changing the password signs out all browsers.</small><form method="post" action="/system/basics" class="form">{}{}</form></section>
</div>"#,
        field("AgentChan address", "agent", "text", r#"required autocomplete="off" placeholder="http://agentchan.local:8080""#),
        field("Pairing code", "code", "text", r#"required autocomplete="off" placeholder="ABCD-EFGH""#),
        button("Pair AgentChan", "primary"),
        field("New password (8+ chars)", "password", "password", r#"required minlength="8" autocomplete="new-password""#),
        button("Change password", "secondary"),
    );
    shared("basics", &body)
}

pub async fn basics(_: Admin, State(app): State<App>) -> Html<String> {
    basics_page(&app, "")
}

pub async fn set_basics(_: Admin, State(app): State<App>, Form(f): Fields) -> Response {
    let get = |k: &str| f.get(k).map(String::as_str).unwrap_or("");
    if f.contains_key("forget") {
        agent::forget(&app);
        return basics_page(&app, "").into_response();
    }
    if f.contains_key("find") {
        let said = match app.set("find", (get("find") == "0").then_some("off")) {
            Ok(()) => String::new(),
            Err(e) => alert("danger", &e.to_string()),
        };
        return basics_page(&app, &said).into_response();
    }
    if f.contains_key("public_url") {
        let raw = get("public_url").trim().trim_end_matches('/');
        let said = if raw.is_empty() {
            app.set("public_url", None).err().map_or(String::new(), |e| alert("danger", &e.to_string()))
        } else if raw.starts_with("http://") || raw.starts_with("https://") {
            app.set("public_url", Some(raw)).err().map_or(String::new(), |e| alert("danger", &e.to_string()))
        } else {
            alert("danger", "Address must start with http:// or https://")
        };
        return basics_page(&app, &said).into_response();
    }
    if f.contains_key("owner_bday") {
        let raw = get("owner_bday").trim();
        let ok = raw.is_empty()
            || (raw.len() == 5
                && raw.as_bytes()[2] == b'-'
                && raw[0..2].parse::<u8>().is_ok_and(|m| (1..=12).contains(&m))
                && raw[3..5].parse::<u8>().is_ok_and(|d| (1..=31).contains(&d)));
        let said = if !ok {
            alert("danger", "Use MM-DD, e.g. 05-14")
        } else {
            app.set("owner_bday", (!raw.is_empty()).then_some(raw)).err().map_or(String::new(), |e| alert("danger", &e.to_string()))
        };
        return basics_page(&app, &said).into_response();
    }
    if f.contains_key("agent") {
        let said = match agent::pair(&app, get("agent"), get("code")).await {
            Ok(()) => String::new(),
            Err(e) => alert("danger", &e.to_string()),
        };
        return basics_page(&app, &said).into_response();
    }
    match app.set_password(get("password")) {
        // every session ends with the old password, this one too
        Ok(()) => Redirect::to("/login").into_response(),
        Err(e) => basics_page(&app, &alert("danger", &e.to_string())).into_response(),
    }
}

fn size(p: &std::path::Path) -> u64 {
    let Ok(dir) = std::fs::read_dir(p) else { return 0 };
    dir.flatten().map(|e| e.metadata().map_or(0, |m| if m.is_dir() { size(&e.path()) } else { m.len() })).sum()
}

fn lines(app: &App, log: Vec<(i64, String)>) -> String {
    let rows: String =
        log.iter().rev().map(|(at, l)| format!("<tr><td>{}</td><td>{}</td></tr>", when(app, *at), esc(l))).collect();
    format!(r#"<div class="scroll"><table class="table">{rows}</table></div>"#)
}

pub async fn server(_: Admin, State(app): State<App>) -> Html<String> {
    let body = format!(
        r#"<div class="card"><table class="table"><tr><th>Version</th><td>{}</td></tr><tr><th>Disk used</th><td>{:.1} MB</td></tr><tr><th>Clock</th><td>{}</td></tr></table></div>
<div class="row"><a class="btn btn-secondary" href="/system/full-backup">{} Full backup</a></div>{}"#,
        env!("CARGO_PKG_VERSION"),
        size(app.dir()) as f64 / 1e6,
        app.local(now()).format("%Y-%m-%d %H:%M %Z"),
        icon("down"),
        lines(&app, app.log_lines()),
    );
    shared("server", &body)
}

pub async fn order(_: Admin, State(app): State<App>, Form(f): Fields) -> StatusCode {
    let ids: Vec<i64> = f.get("ids").map_or("", |s| s).split(',').filter_map(|s| s.parse().ok()).collect();
    match app.set_order(&ids) {
        Ok(()) => StatusCode::NO_CONTENT,
        Err(_) => StatusCode::INTERNAL_SERVER_ERROR,
    }
}

fn download(name: &str, kind: &str, body: Vec<u8>) -> Response {
    let disposition = format!("attachment; filename=\"{name}\"");
    ([(header::CONTENT_TYPE, kind.to_string()), (header::CONTENT_DISPOSITION, disposition)], body).into_response()
}

/// The full backup as a stream. The file is unlinked at once and goes when it is read.
async fn packed(app: App) -> Res<Body> {
    let file = tokio::task::spawn_blocking(move || -> Res<std::fs::File> {
        let tmp = app.dir().join(format!("download-{}.tar", hex(&random::<6>()?)));
        let out = app.full_backup(&tmp).and_then(|()| Ok(std::fs::File::open(&tmp)?));
        let _ = std::fs::remove_file(&tmp);
        out
    })
    .await??;
    let chunks = stream::unfold(tokio::fs::File::from_std(file), |mut f| async {
        let mut buf = vec![0; 64 * 1024];
        match f.read(&mut buf).await {
            Ok(0) => None,
            Ok(n) => {
                buf.truncate(n);
                Some((Ok(buf), f))
            }
            Err(e) => Some((Err(e), f)),
        }
    });
    Ok(Body::from_stream(chunks))
}

pub async fn full_backup(_: Admin, State(app): State<App>) -> Response {
    let day = app.local(now()).format("%Y-%m-%d");
    match packed(app.clone()).await {
        Ok(b) => {
            let disposition = format!("attachment; filename=\"petstick-{day}.tar\"");
            ([(header::CONTENT_TYPE, "application/x-tar".to_string()), (header::CONTENT_DISPOSITION, disposition)], b).into_response()
        }
        Err(e) => (StatusCode::INTERNAL_SERVER_ERROR, shared("server", &alert("danger", &e.to_string()))).into_response(),
    }
}

// ---- one home ----

const HOME_TABS: [(&str, &str, &str); 9] = [
    ("pets", "", "Pets"),
    ("history", "?tab=history", "History"),
    ("settings", "?tab=settings", "Settings"),
    ("stick", "?tab=stick", "Stick"),
    ("tell", "?tab=tell", "Telling you"),
    ("social", "?tab=social", "World"),
    ("maker", "?tab=maker", "Maker"),
    ("backup", "?tab=backup", "Backup"),
    ("log", "?tab=log", "Log"),
];

fn home_tab(app: &App, h: &HomeRow, home: &Home, tab: &str, find: &str) -> Res<String> {
    let base = format!("/h/{}", h.slug);
    let pet = home.pet()?;
    let state = pet.as_ref().map(|p| p.state.clone()).unwrap_or_default();
    let number = |k: &str, or: i64| state[k].as_i64().unwrap_or(or);
    Ok(match tab {
        "history" => {
            let mut rows = String::new();
            let mut day = String::new();
            for n in home.history(find, 300)? {
                let at = app.local(n.at);
                let d = at.format("%Y-%m-%d").to_string();
                if d != day {
                    rows.push_str(&format!(r#"<tr><th colspan="3">{d}</th></tr>"#));
                    day = d;
                }
                let words = if n.line.is_empty() { &n.place } else { &n.line };
                rows.push_str(&format!("<tr><td>{}</td><td>{}</td><td>{}</td></tr>", at.format("%H:%M"), esc(&n.what), esc(words)));
            }
            let wipe = if rows.contains("<td>wrote</td>") {
                form(&format!("{base}/forget"), &button("Wipe what was written to him", "danger"))
            } else {
                String::new()
            };
            format!(
                r#"<form class="row" action="{base}"><input type="hidden" name="tab" value="history"><input class="input" type="search" name="find" value="{}" aria-label="Search" placeholder="Search"></form><div class="scroll"><table class="table">{rows}</table></div>{wipe}"#,
                esc(find)
            )
        }
        "tell" => crate::channels::page::tell_tab(app, h)?,
        "social" => crate::social::tab_html(app, h)?,
        "maker" => crate::maker::tab_html(app, h)?,
        "settings" => {
            let waiting = if home.get("set")?.is_some() || home.get("tune")?.is_some() { alert("warning", "Waiting for him.") } else { String::new() };
            let cur_name = home.pet()?.map(|p| p.name).unwrap_or_else(|| h.slug.clone());
            format!(
                r#"{waiting}<div class="sys-grid"><div class="form"><form method="post" action="{base}/rename" class="form card">{}{}</form>
<form method="post" action="{base}/flags" class="form card">{}{}{}</form>{}</div><form method="post" action="{base}/settings" class="form card">{}{}{}{}{}{}{}{}</form></div>"#,
                field("Pet name", "name", "text", &format!(r#"required maxlength="24" value="{}""#, esc(&cur_name))),
                button("Rename", "primary"),
                choice("On the Hub", "hidden", h.hidden as i64, &[(0, "Shown"), (1, "Hidden")]),
                choice("Gets the agent's messages", "claude", h.claude as i64, &[(1, "Yes"), (0, "No")]),
                button("Keep", "secondary"),
                tune_cards(app, &base),
                choice("Brightness", "bright", number("bright", 2), &[(1, "Low"), (2, "Middle"), (3, "High")]),
                choice("Sound", "sound", number("sound", 1), &[(1, "On"), (0, "Off")]),
                choice("Sleeps after", "sleep", number("sleep", 60), &[(30, "30 s"), (60, "1 min"), (120, "2 min")]),
                choice("Listens for Claude", "claude", number("claude", 0), &[(1, "Yes"), (0, "No")]),
                choice("Weather outside", "weather", number("weather", 1), &[(1, "Show"), (0, "Hide")]),
                choice("Time outside", "clock", number("clock", 1), &[(1, "Show"), (0, "Hide")]),
                town_field(&state),
                button("Send to him", "primary"),
            )
        }
        "stick" => {
            let seen = if h.seen > 0 { when(app, h.seen) } else { "never".into() };
            let others: Vec<_> = app.homes().unwrap_or_default().into_iter().filter(|o| o.id != h.id && !o.aside).collect();
            let visit_card = if others.is_empty() {
                String::new()
            } else {
                let mut btns = String::new();
                for o in others {
                    btns.push_str(&form(
                        &format!("{base}/visit_stick"),
                        &format!(r#"<input type="hidden" name="target" value="{}">{}"#, esc(&o.slug), button(&format!("Visit {}", esc(&o.slug)), "primary")),
                    ));
                }
                format!(r#"<div class="card"><h4>Visit another stick</h4><div class="row">{btns}</div></div>"#)
            };
            format!(
                r#"<div class="card"><table class="table"><tr><th>Now</th><td>{}</td></tr><tr><th>Last seen</th><td>{seen}</td></tr><tr><th>Battery</th><td>{} %</td></tr><tr><th>Firmware</th><td>{}</td></tr></table></div>{visit_card}{}"#,
                dot(app, h),
                state["battery"].as_i64().map_or("?".into(), |b| b.to_string()),
                esc(state["fw"].as_str().unwrap_or("?")),
                form(&format!("{base}/pair"), &button("Pair a new stick in his place", "secondary")),
            )
        }
        "backup" => {
            let mut rows = String::new();
            for s in home.saves()? {
                let put = format!(
                    r#"<details><summary class="btn btn-ghost">Put back</summary>{}</details>"#,
                    form(&format!("{base}/restore"), &(hidden("save", &s.id.to_string()) + &button("Yes, put him back to this", "danger")))
                );
                rows.push_str(&format!("<tr><td>{}</td><td>{}</td><td>{put}</td></tr>", when(app, s.at), esc(&s.why)));
            }
            let waiting = if home.get("restore")?.is_some() { alert("warning", "Waiting for him.") } else { String::new() };
            format!(r#"{waiting}<div class="scroll"><table class="table">{rows}</table></div>"#)
        }
        "log" => lines(app, home.log_lines()?),
        _ => {
            let mut rows = String::new();
            for p in home.pets()? {
                rows.push_str(&format!(
                    r#"<tr><td>{}</td><td>{}</td><td class="whole">{} – {}</td><td>{}</td></tr>"#,
                    esc(&p.name),
                    esc(&p.stage),
                    app.local(p.first).format("%Y-%m-%d"),
                    app.local(p.last).format("%Y-%m-%d"),
                    icon_link(&format!("{base}/export/{}", p.gen), "down", "Export"),
                ));
            }
            let mut pictures = String::new();
            for p in home.pictures(None)? {
                let id = p.id.to_string();
                let (op, eye, word) = if p.hidden { ("show", "eye-off", "Show") } else { ("hide", "eye", "Hide") };
                let act = |op: &str, i: &str, word: &str| {
                    form(
                        &format!("{base}/picture"),
                        &format!(
                            r#"{}{}<button class="btn btn-ghost" title="{word}" aria-label="{word}">{}</button>"#,
                            hidden("id", &id),
                            hidden("do", op),
                            icon(i)
                        ),
                    )
                };
                pictures.push_str(&format!(
                    r#"<div class="card"><img class="picture" src="/p/{}/pic/{id}.png" alt="{}" loading="lazy"><div class="row">{}<details><summary class="btn btn-ghost" title="Delete" aria-label="Delete">{}</summary>{}</details></div></div>"#,
                    h.slug,
                    esc(&p.line),
                    act(op, eye, word),
                    icon("trash"),
                    act("delete", "trash", "Delete for good"),
                ));
            }
            let aside = if h.aside {
                format!(
                    r#"{}<form method="post" action="{base}/delete" class="form card">{}{}</form>"#,
                    form(&format!("{base}/aside"), &(hidden("aside", "0") + &button("Bring him back", "primary"))),
                    field("Delete for good: type his name", "name", "text", &format!(r#"required placeholder="{}""#, h.slug)),
                    button("Delete", "danger"),
                )
            } else {
                form(&format!("{base}/aside"), &(hidden("aside", "1") + &button("Put aside", "secondary")))
            };
            format!(r#"<div class="scroll"><table class="table">{rows}</table></div><div class="cards">{pictures}</div>{aside}"#)
        }
    })
}

/// His guitar: local `rtttl/` library, live `rtttl.com` search, or custom ringtone text/file.
fn tune_cards(app: &App, base: &str) -> String {
    let teach = button("Teach him", "primary");
    let forget = button("Forget yours", "ghost");
    let lib = crate::tune::library(app);
    let mut lib_rows = String::new();
    for (fname, title, rtttl) in &lib {
        lib_rows.push_str(&format!(
            r#"<div class="row sys-row"><div><b>{}</b> <small class="hint">{}</small></div>{}</div>"#,
            esc(title),
            esc(fname),
            form(&format!("{base}/tune"), &(hidden("tune", rtttl) + &button("Teach", "secondary"))),
        ));
    }
    if lib_rows.is_empty() {
        lib_rows.push_str(r#"<small class="hint">Put <code>.rtttl</code> files in your <code>rtttl/</code> folder (or search rtttl.com below) to build your library.</small>"#);
    }
    let online_js = format!(
        r#"<script>(()=>{{const f=document.getElementById('rtttl-search'),out=document.getElementById('rtttl-results');
if(!f||!out)return;
f.addEventListener('submit',async e=>{{e.preventDefault();const q=f.q.value.trim();out.innerHTML='<small class="hint">Searching rtttl.com…</small>';
try{{const r=await fetch('{base}/tunes/search?q='+encodeURIComponent(q));const list=await r.json();
if(!list.length){{out.innerHTML='<small class="hint">No playable tunes found on rtttl.com for that query.</small>';return;}}
out.innerHTML=list.map(t=>`<div class="row sys-row"><div><b>${{t.title}}</b> <small class="hint">${{t.slug}}</small></div><form method="post" action="{base}/tunes/pick" class="row"><input type="hidden" name="slug" value="${{t.slug}}"><input type="hidden" name="tune" value="${{t.rtttl.replace(/"/g,'&quot;')}}"><button class="btn btn-primary">Save &amp; Teach</button></form></div>`).join('');
}}catch(_){{out.innerHTML='<small class="hint">Could not reach rtttl.com right now.</small>';}}}});}})();</script>"#
    );
    format!(
        r#"<section class="card sys-card"><h3>Guitar · Local Library ({count} tunes)</h3><div class="scroll" style="max-height:18rem">{lib_rows}</div></section>
<section class="card sys-card"><h3>Search rtttl.com</h3><small class="hint">Search <code>rtttl.com/ringtones</code> directly, save into your <code>rtttl/</code> folder, and teach your pet in one click.</small><form id="rtttl-search" class="row"><input class="input" type="search" name="q" placeholder="rick roll, pokemon, nokia, chop suey…"><button class="btn btn-primary" type="submit">Search</button></form><div id="rtttl-results"></div></section>
<div class="card form"><h3>Custom RTTTL</h3>
<form method="post" action="{base}/tune" class="form" data-tune-form>
<textarea class="input" name="tune" rows="4" spellcheck="false" aria-label="Ringtone text" title="A ringtone in RTTTL text: 1 to 90 s, at most 511 characters. Any song you find in this format works." placeholder="name:d=4,o=5,b=120:c,e,g"></textarea><input class="input" type="file" accept=".rtttl,.txt" aria-label="Ringtone file">
<div class="row">{teach}<button class="btn btn-secondary icon-btn" type="button" data-test title="Hear it" aria-label="Hear it">{}</button></div></form>{}</div><script>{}</script>{online_js}"#,
        icon("play"),
        form(&format!("{base}/tune"), &(hidden("forget", "1") + &forget)),
        include_str!("tune.js"),
        count = lib.len(),
    )
}

pub async fn tune_search(_: Admin, State(app): State<App>, Path(slug): Path<String>, Query(q): Query<HashMap<String, String>>) -> Response {
    if app.by_slug(&slug).is_none() {
        return missing();
    }
    let query = q.get("q").map(String::as_str).unwrap_or("");
    let base = std::env::var("RTTTL_SITE").unwrap_or_else(|_| "https://rtttl.com".into());
    match crate::tune::search_online(query, &base).await {
        Ok(list) => {
            let items: Vec<_> = list.into_iter().map(|(s, t, r)| serde_json::json!({"slug": s, "title": t, "rtttl": r})).collect();
            axum::Json(items).into_response()
        }
        Err(_) => (StatusCode::BAD_GATEWAY, axum::Json(serde_json::json!([]))).into_response(),
    }
}

pub async fn tune_pick(_: Admin, State(app): State<App>, Path(slug): Path<String>, Form(f): Fields) -> Response {
    let Some(h) = app.by_slug(&slug) else { return missing() };
    let tslug = f.get("slug").map(String::as_str).unwrap_or("tune");
    let raw = f.get("tune").map(String::as_str).unwrap_or("");
    match crate::tune::clean(raw) {
        Some(cleaned) => {
            let _ = crate::tune::save_to_folder(&app, tslug, &cleaned);
            match app.change_tune(h.id, &cleaned) {
                Ok(()) => Redirect::to(&format!("/h/{slug}?tab=settings")).into_response(),
                Err(e) => home_page(&app, &h, "settings", "", &alert("danger", &e.to_string())),
            }
        }
        None => home_page(&app, &h, "settings", "", &alert("danger", "That ringtone cannot be played on the stick.")),
    }
}

pub(crate) fn home_page(app: &App, h: &HomeRow, tab: &str, find: &str, above: &str) -> Response {
    let base = format!("/h/{}", h.slug);
    let body = app.home(h.id).and_then(|home| home_tab(app, h, &home, tab, find));
    let body = body.unwrap_or_else(|e| alert("danger", &format!("{e}. Restore it from a full backup.")));
    let nav = icon_link(&format!("/p/{}", h.slug), "eye", "His page") + &icon_link("/system", "cog", "System");
    page(&h.slug, &nav, &(tabs(&base, tab, &HOME_TABS) + above + &body)).into_response()
}

pub(crate) fn missing() -> Response {
    (StatusCode::NOT_FOUND, page("Nobody here", "", "")).into_response()
}

pub async fn home(_: Admin, State(app): State<App>, Path(slug): Path<String>, Query(q): Query<HashMap<String, String>>) -> Response {
    let Some(h) = app.by_slug(&slug) else { return missing() };
    let get = |k: &str| q.get(k).map_or("", |s| s);
    let tab = if q.contains_key("tab") { get("tab") } else { "pets" };
    home_page(&app, &h, tab, get("find"), "")
}

/// His town, for the sky and the weather. A stick that does not tell it gets no field: sent empty it would be lost.
fn town_field(state: &serde_json::Value) -> String {
    let Some(town) = state["town"].as_str() else { return String::new() };
    let lost = if !town.is_empty() && state["located"].as_i64() == Some(0) { alert("warning", "Not found yet. Check the spelling.") } else { String::new() };
    format!("{}{lost}", field("Town", "town", "text", &format!(r#"maxlength="63" autocomplete="off" value="{}""#, esc(town))))
}

pub async fn export(_: Admin, State(app): State<App>, Path((slug, gen)): Path<(String, i64)>) -> Response {
    let Some(h) = app.by_slug(&slug) else { return missing() };
    let out = (|| -> Res<Option<serde_json::Value>> {
        let home = app.home(h.id)?;
        let Some(p) = home.pets()?.into_iter().find(|p| p.gen == gen) else { return Ok(None) };
        let days: Vec<_> = home
            .history("", 100_000)?
            .into_iter()
            .filter(|n| n.gen == gen)
            .map(|n| serde_json::json!({ "at": n.at, "what": n.what, "line": n.line, "place": n.place }))
            .collect();
        let trees: Vec<_> = home.trees(gen)?.into_iter().map(|t| serde_json::json!({ "day": t.day, "n": t.n, "data": t.data })).collect();
        Ok(Some(serde_json::json!({ "trees": trees, "name": p.name, "stage": p.stage, "first": p.first, "last": p.last, "state": p.state, "history": days })))
    })();
    match out {
        Ok(Some(v)) => download(&format!("{}-{gen}.json", h.slug), "application/json", v.to_string().into_bytes()),
        _ => missing(),
    }
}

pub async fn act(_: Admin, State(app): State<App>, Path((slug, action)): Path<(String, String)>, Form(f): Fields) -> Response {
    let Some(h) = app.by_slug(&slug) else { return missing() };
    let get = |k: &str| f.get(k).map_or("", |s| s);
    let num = |k: &str| get(k).parse::<i64>().ok();
    let back = |tab: &str| if tab == "pets" { format!("/h/{slug}") } else { format!("/h/{slug}?tab={tab}") };
    let done: Res<String> = (|| {
        Ok(match action.as_str() {
            "rename" => {
                let clean = app.home(h.id)?.rename(get("name"))?;
                app.log(&format!("{slug}: renamed to {clean}"));
                back("settings")
            }
            "visit_stick" => {
                // Stick-to-stick visit: send this pet (kin + name) to visit another home's stick
                let target_slug = get("target");
                let Some(target) = app.by_slug(target_slug).filter(|t| t.id != h.id && !t.aside) else {
                    return Err("target stick not found".into());
                };
                let src_home = app.home(h.id)?;
                let src_pet = src_home.pet()?;
                let (kin, name) = match &src_pet {
                    Some(p) => (p.state["kin"].as_u64().unwrap_or(0).min(31), p.name.clone()),
                    None => (0, h.slug.clone()),
                };
                let msg = serde_json::json!({"type": "visit", "kin": kin, "name": name}).to_string();
                app.push(target.id, crate::app::Push::Send(msg));
                let tnow = now();
                let _ = src_home.add_news(tnow, tnow, "friend", &format!("Visited {}!", target.slug), "", 0, "");
                let _ = app.home(target.id)?.add_news(tnow, tnow, "friend", &format!("{name} came to visit!"), "", 0, "");
                app.log(&format!("{slug}: visited {}", target.slug));
                back("stick")
            }
            "settings" => {
                let mut change = serde_json::Map::new();
                for (k, ok) in [("bright", &[1, 2, 3][..]), ("sound", &[0, 1]), ("sleep", &[30, 60, 120]), ("claude", &[0, 1]), ("weather", &[0, 1]), ("clock", &[0, 1])] {
                    if let Some(v) = num(k).filter(|v| ok.contains(v)) {
                        change.insert(k.into(), v.into());
                    }
                }
                if let Some(t) = f.get("town") {
                    let town: String = t.trim().chars().filter(|c| !c.is_control()).collect();
                    if town.len() > 63 {
                        return Err("That town name is too long. Use 63 letters or fewer.".into());
                    }
                    // Sent only when it differs from what he says, so a page left open undoes nothing
                    let told = app.home(h.id)?.pet()?.and_then(|p| p.state["town"].as_str().map(str::to_string));
                    if told.is_some_and(|was| was != town) {
                        change.insert("town".into(), town.into());
                    }
                }
                app.change_setting(h.id, change.into())?;
                back("settings")
            }
            "flags" => {
                app.set_flags(h.id, num("hidden") == Some(1), num("claude") == Some(1))?;
                back("settings")
            }
            "tune" => {
                let text = if num("forget") == Some(1) {
                    String::new()
                } else {
                    crate::tune::clean(get("tune")).ok_or("That is not a ringtone he can play. It looks like name:d=4,o=5,b=120:c,e,g and lasts 1 to 90 s.")?
                };
                app.change_tune(h.id, &text)?;
                back("settings")
            }
            "restore" => {
                app.restore(h.id, num("save").ok_or("which save?")?)?;
                app.log(&format!("{slug}: a save is to be put back"));
                back("backup")
            }
            "forget" => {
                app.home(h.id)?.forget_written()?;
                back("history")
            }
            "aside" => {
                app.set_aside(h.id, num("aside") == Some(1))?;
                app.log(&format!("{slug}: {}", if num("aside") == Some(1) { "put aside" } else { "brought back" }));
                back("pets")
            }
            "delete" => {
                app.delete_home(h.id, get("name"))?;
                app.log(&format!("{slug}: deleted for good"));
                "/system".into()
            }
            "picture" => {
                let home = app.home(h.id)?;
                let id = num("id").ok_or("which picture?")?;
                match get("do") {
                    "hide" => home.hide_picture(id, true)?,
                    "show" => home.hide_picture(id, false)?,
                    "delete" => home.delete_picture(id)?,
                    _ => return Err("hide, show or delete".into()),
                }
                back("pets")
            }
            _ => return Err("no such thing to do".into()),
        })
    })();
    if action == "pair" {
        return home_page(&app, &h, "stick", "", &code_card(&app, Some(h.id)));
    }
    match done {
        Ok(to) => Redirect::to(&to).into_response(),
        Err(e) => home_page(&app, &h, if action == "tune" { "settings" } else { "pets" }, "", &alert("danger", &e.to_string())),
    }
}
