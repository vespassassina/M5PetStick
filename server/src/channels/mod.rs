//! He writes to you, and you write back. Off until a channel is added.
//!
//! What is to be said waits in the `outbox` table. A message is marked as
//! sending before it leaves, so a restart never says it twice.

pub(crate) mod page;
mod send;
pub mod talk;

use crate::app::{lock, random, App};
use crate::store::{now, Res};
use chrono::Timelike;
use rusqlite::params;
use serde::{Deserialize, Serialize};
use serde_json::Value;
use std::collections::{BTreeMap, HashMap};
use std::io::Write;
use std::os::unix::fs::OpenOptionsExt;
use std::sync::Mutex;
use std::time::Duration;
use tokio::sync::Notify;

pub(crate) const SCHEMA: &str = "
CREATE TABLE IF NOT EXISTS outbox(id INTEGER PRIMARY KEY, home INTEGER, channel INTEGER, dest INTEGER, kind TEXT, words TEXT,
  picture INTEGER, at INTEGER, due INTEGER, tries INTEGER DEFAULT 0, state TEXT, batch INTEGER DEFAULT 0, day TEXT DEFAULT '');
";

/// The kinds of news, as the pages name them. The last says whether it starts ticked.
pub(crate) const KINDS: [(&str, &str, bool); 6] = [
    ("postcard", "Postcards from a trip", true),
    ("picture", "Every other picture", false),
    ("away", "He leaves or comes back", true),
    ("big", "Big days", true),
    ("stick", "Stick low or not heard", true),
    ("server", "Hub trouble", true),
];

const DAILY: i64 = 3;
const UNHEARD: i64 = 172_800;

#[derive(Default)]
pub struct State {
    file: Mutex<()>,
    wake: Notify,
}

#[derive(Clone, Default, Serialize, Deserialize)]
#[serde(default)]
pub struct Config {
    /// Silence for everyone until then.
    pub quiet_until: i64,
    pub mail: Mail,
    pub ntfy: Ntfy,
    pub channels: Vec<Channel>,
}

#[derive(Clone, Default, Serialize, Deserialize)]
#[serde(default)]
pub struct Mail {
    pub preset: String,
    pub host: String,
    pub port: u16,
    /// "tls", "starttls", or "none" (for a test server; the pages never set it).
    pub tls: String,
    pub user: String,
    pub password: String,
    pub from: String,
}

#[derive(Clone, Serialize, Deserialize)]
#[serde(default)]
pub struct Ntfy {
    pub server: String,
    pub token: String,
}

impl Default for Ntfy {
    fn default() -> Ntfy {
        Ntfy { server: "https://ntfy.sh".into(), token: String::new() }
    }
}

#[derive(Clone, Serialize, Deserialize)]
#[serde(default)]
pub struct Channel {
    pub id: u32,
    pub home: i64,
    /// "telegram", "ntfy", "discord" or "email".
    pub kind: String,
    /// Bot token, topic or webhook address. Secret.
    pub key: String,
    /// The email address.
    pub to: String,
    pub kinds: Vec<String>,
    pub quiet_from: u32,
    pub quiet_to: u32,
    /// Another Telegram API, for tests.
    pub api: String,
    pub chats: Vec<Chat>,
}

impl Default for Channel {
    fn default() -> Channel {
        Channel {
            id: 0,
            home: 0,
            kind: String::new(),
            key: String::new(),
            to: String::new(),
            kinds: Vec::new(),
            quiet_from: 22,
            quiet_to: 8,
            api: String::new(),
            chats: Vec::new(),
        }
    }
}

#[derive(Clone, Default, Serialize, Deserialize)]
#[serde(default)]
pub struct Chat {
    pub id: i64,
    pub name: String,
    pub ok: bool,
    /// What he was told to give the keeper.
    pub code: String,
}

impl Config {
    pub fn add(&mut self, mut c: Channel) -> u32 {
        while c.id == 0 || self.channels.iter().any(|x| x.id == c.id) {
            c.id = random::<4>().map_or(c.id + 1, u32::from_le_bytes);
        }
        let id = c.id;
        self.channels.push(c);
        id
    }

    pub(crate) fn channel(&self, id: u32) -> Option<&Channel> {
        self.channels.iter().find(|c| c.id == id)
    }

    /// Error texts must not carry a key.
    fn scrub(&self, mut words: String) -> String {
        let secrets = [&self.ntfy.token, &self.mail.password];
        let keys = self.channels.iter().map(|c| &c.key);
        for s in secrets.into_iter().chain(keys).filter(|s| s.len() > 3) {
            words = words.replace(s.as_str(), "…");
        }
        words
    }
}

fn read(app: &App) -> Res<Config> {
    match std::fs::read(app.dir().join("channels.json")) {
        Ok(b) => Ok(serde_json::from_slice(&b)?),
        Err(e) if e.kind() == std::io::ErrorKind::NotFound => Ok(Config::default()),
        Err(e) => Err(e.into()),
    }
}

pub fn load(app: &App) -> Res<Config> {
    let _file = lock(&app.channels().file);
    read(app)
}

/// Read, change, and write back, in a file only the Hub can read.
pub fn update<R>(app: &App, change: impl FnOnce(&mut Config) -> R) -> Res<R> {
    let _file = lock(&app.channels().file);
    let mut cfg = read(app)?;
    let before = names(app, &cfg);
    let out = change(&mut cfg);
    let tmp = app.dir().join("channels.json.new");
    let _ = std::fs::remove_file(&tmp);
    let mut f = std::fs::OpenOptions::new().write(true).create_new(true).mode(0o600).open(&tmp)?;
    f.write_all(&serde_json::to_vec_pretty(&cfg)?)?;
    f.sync_all()?;
    std::fs::rename(&tmp, app.dir().join("channels.json"))?;
    // Names only, so that after a lost disk the System page can say what to type
    // again. One that was removed on purpose leaves the list.
    let after = names(app, &cfg);
    let removed = minus(before, &after);
    let mut list = minus(minus(listed(app), &after), &removed);
    list.extend(after);
    app.set("channels_listed", Some(&serde_json::to_string(&list)?))?;
    Ok(out)
}

fn names(app: &App, cfg: &Config) -> Vec<String> {
    cfg.channels.iter().filter_map(|c| app.row(c.home).ok().map(|h| format!("{}: {}", h.slug, c.kind))).collect()
}

fn listed(app: &App) -> Vec<String> {
    app.get("channels_listed").and_then(|v| serde_json::from_str(&v).ok()).unwrap_or_default()
}

/// Each one in `gone` takes one like it out of `all`.
fn minus(mut all: Vec<String>, gone: &[String]) -> Vec<String> {
    for g in gone {
        if let Some(i) = all.iter().position(|a| a == g) {
            all.remove(i);
        }
    }
    all
}

/// What was set up once and is not here now.
pub(crate) fn lost(app: &App, cfg: &Config) -> Vec<String> {
    minus(listed(app), &names(app, cfg))
}

pub(crate) fn name(app: &App, home: i64) -> String {
    let pet = app.home(home).ok().and_then(|h| h.pet().ok().flatten());
    pet.map(|p| p.name).filter(|n| !n.is_empty()).unwrap_or_else(|| "Your pet".into())
}

/// Deep link to the pet's page (or specific picture) when a Hub web address is configured.
pub(crate) fn deep_link(app: &App, home: i64, picture_id: Option<i64>) -> Option<String> {
    let raw = app.get("public_url").or_else(|| std::env::var("PUBLIC_URL").ok())?;
    let base = raw.trim().trim_end_matches('/');
    if !(base.starts_with("http://") || base.starts_with("https://")) {
        return None;
    }
    let slug = app.row(home).ok()?.slug;
    match picture_id.filter(|&id| id > 0) {
        Some(id) => Some(format!("{base}/p/{slug}/show#p{id}")),
        None => Some(format!("{base}/p/{slug}")),
    }
}

pub fn tell_at(app: &App, home: i64, kind: &str, words: &str, picture: i64, at: i64) -> Res<()> {
    if app.row(home)?.aside {
        return Ok(());
    }
    let cfg = load(app)?;
    // Leaving for space is one of the big days, and the daily limit does not hold it back.
    let ticked = if kind == "space" { "big" } else { kind };
    for c in cfg.channels.iter().filter(|c| c.home == home && c.kinds.iter().any(|k| k == ticked)) {
        let dests: Vec<i64> = match c.kind.as_str() {
            "telegram" => c.chats.iter().filter(|x| x.ok).map(|x| x.id).collect(),
            _ => vec![0],
        };
        for dest in dests {
            app.db().execute(
                "INSERT INTO outbox(home,channel,dest,kind,words,picture,at,due,state)
                 SELECT ?1,?2,?3,?4,?5,?6,?7,?7,'waiting' WHERE NOT EXISTS(SELECT 1 FROM outbox
                   WHERE channel=?2 AND dest=?3 AND kind=?4 AND words=?5 AND picture=?6 AND abs(at-?7) < 600)",
                params![home, c.id, dest, kind, words, picture, at],
            )?;
        }
    }
    app.channels().wake.notify_one();
    Ok(())
}

fn tell(app: &App, home: i64, kind: &str, words: &str, picture: i64) {
    if let Err(e) = tell_at(app, home, kind, words, picture, now()) {
        eprintln!("channels, home {home}: {e}");
    }
}

// ---- what happens to him ----

/// A moment the stick reported. Old ones are history, not news.
pub(crate) fn event(app: &App, home: i64, what: &str, ago: i64) {
    let (kind, words) = match what.trim_start_matches("pet_") {
        "hatched" => ("big", "has hatched."),
        "grew" => ("big", "has grown."),
        "wed" => ("big", "got married."),
        "baby" => ("big", "has a baby."),
        "party" => ("big", "is having a party."),
        "space" => ("space", "has left for space."),
        "sailed" => ("away", "has sailed off on a trip."),
        "returned" => ("away", "is back home."),
        _ => return,
    };
    if ago > UNHEARD {
        return;
    }
    tell(app, home, kind, &format!("{} {words}", name(app, home)), 0);
}

/// A new picture has all its pixels.
pub(crate) fn shot(app: &App, home: i64, id: i64, who: i64) {
    let Ok(h) = app.home(home) else { return };
    let (Ok(Some(pet)), Ok(list)) = (h.pet(), h.pictures(None)) else { return };
    let Some(p) = list.iter().find(|p| p.id == id) else { return };
    let line = if p.line.is_empty() { String::new() } else { format!(" {}", p.line) };
    if who == 2 && pet.state["doing"] == "at sea" {
        let place = if p.place.is_empty() { "far away" } else { &p.place };
        tell(app, home, "postcard", &format!("A postcard from {} in {place}.{line}", pet.name), id);
    } else {
        tell(app, home, "picture", &format!("A picture from {}.{line}", pet.name), id);
    }
}

/// The stick says how full it is.
pub(crate) fn battery(app: &App, home: i64, level: &Value) {
    let _ = app.set(&format!("unheard:{home}"), None);
    let Some(b) = level.as_i64() else { return };
    let flag = format!("flat:{home}");
    if b > 30 {
        let _ = app.set(&flag, None);
    } else if (0..=15).contains(&b) && app.get(&flag).is_none() {
        let _ = app.set(&flag, Some("1"));
        tell(app, home, "stick", &format!("{}'s stick is low on battery: {b}%.", name(app, home)), 0);
    }
}

/// The nightly backup ended. A failure is told once, until one works.
pub fn backup(app: &App, ok: bool, at: i64) {
    if ok {
        let _ = app.set("backup_told", None);
        return;
    }
    if app.get("backup_told").is_some() {
        return;
    }
    let _ = app.set("backup_told", Some("1"));
    for h in app.homes().unwrap_or_default() {
        let words = format!("The Hub could not back up {} tonight.", name(app, h.id));
        if let Err(e) = tell_at(app, h.id, "server", &words, 0, at) {
            eprintln!("channels, home {}: {e}", h.id);
        }
    }
}

/// Sticks that have said nothing for two days.
fn unheard(app: &App, cfg: &Config, at: i64) -> Res<()> {
    for h in app.homes()? {
        if h.aside || h.seen == 0 || at - h.seen < UNHEARD || app.online(h.id) || !cfg.channels.iter().any(|c| c.home == h.id) {
            continue;
        }
        let flag = format!("unheard:{}", h.id);
        let seen = h.seen.to_string();
        if app.get(&flag).as_deref() == Some(seen.as_str()) {
            continue;
        }
        app.set(&flag, Some(&seen))?;
        let words = format!("{}'s stick has not been heard from for two days.", name(app, h.id));
        tell_at(app, h.id, "stick", &words, 0, at)?;
    }
    Ok(())
}

// ---- sending ----

struct Waiting {
    id: i64,
    kind: String,
    words: String,
    picture: i64,
}

type Group = (i64, u32, i64, i64); // home, channel, chat, tries so far

fn quiet(c: &Channel, hour: u32) -> bool {
    let (from, to) = (c.quiet_from, c.quiet_to);
    match from.cmp(&to) {
        std::cmp::Ordering::Less => hour >= from && hour < to,
        std::cmp::Ordering::Greater => hour >= from || hour < to,
        std::cmp::Ordering::Equal => false,
    }
}

fn due(app: &App, at: i64) -> Res<BTreeMap<Group, Vec<Waiting>>> {
    let db = app.db();
    let mut q = db.prepare(
        "SELECT home,channel,dest,tries,id,kind,words,picture FROM outbox WHERE state='waiting' AND due<=? ORDER BY id",
    )?;
    let mut groups: BTreeMap<Group, Vec<Waiting>> = BTreeMap::new();
    let mut rows = q.query([at])?;
    while let Some(r) = rows.next()? {
        groups
            .entry((r.get(0)?, r.get(1)?, r.get(2)?, r.get(3)?))
            .or_default()
            .push(Waiting { id: r.get(4)?, kind: r.get(5)?, words: r.get(6)?, picture: r.get(7)? });
    }
    Ok(groups)
}

fn held(app: &App, home: i64, at: i64) -> Res<bool> {
    let until = app.get(&format!("hush_until:{home}")).and_then(|v| v.parse().ok()).unwrap_or(0);
    Ok(at < until || app.row(home)?.aside)
}

/// Sends what may be sent at this moment.
pub async fn run_once(app: &App, at: i64) {
    if let Err(e) = round(app, at).await {
        eprintln!("channels: {e}");
    }
}

async fn round(app: &App, at: i64) -> Res<()> {
    let cfg = load(app)?;
    unheard(app, &cfg, at)?;
    if at < cfg.quiet_until {
        return Ok(());
    }
    let local = app.local(at);
    let day = local.format("%Y-%m-%d").to_string();
    let mut going = Vec::new();
    for ((home, channel, dest, tries), rows) in due(app, at)? {
        let ids: Vec<String> = rows.iter().map(|w| w.id.to_string()).collect();
        let ids = ids.join(",");
        let known = cfg.channel(channel).filter(|c| c.home == home);
        let gone = match known {
            None => true,
            Some(c) => c.kind == "telegram" && !c.chats.iter().any(|x| x.ok && x.id == dest),
        };
        if gone {
            app.db().execute(&format!("DELETE FROM outbox WHERE id IN ({ids})"), [])?;
            continue;
        }
        let Some(c) = known else { continue };
        if held(app, home, at)? || quiet(c, local.hour()) {
            continue;
        }
        let today: i64 = app.db().query_row(
            "SELECT COUNT(DISTINCT batch) FROM outbox WHERE channel=? AND dest=? AND day=? AND state IN ('sent','sending','lost')",
            params![channel, dest, day],
            |r| r.get(0),
        )?;
        if today >= DAILY && !rows.iter().any(|w| w.kind == "space") {
            continue;
        }
        let words: Vec<&str> = rows.iter().map(|w| w.words.as_str()).collect();
        let pic_id = rows.iter().rev().map(|w| w.picture).find(|p| *p > 0);
        let picture = pic_id.and_then(|p| app.home(home).and_then(|h| h.picture_file(p, true)).ok());
        let mut body = words.join("\n");
        if let Some(link) = deep_link(app, home, pic_id) {
            body.push('\n');
            body.push_str(&link);
        }
        app.db().execute(&format!("UPDATE outbox SET state='sending', batch=?, day=? WHERE id IN ({ids})"), params![rows[0].id, day])?;
        going.push((home, c, dest, tries, ids, body, picture));
    }
    let cfg = &cfg;
    futures_util::future::join_all(going.into_iter().map(|(home, c, dest, tries, ids, words, picture)| async move {
        let who = name(app, home);
        let done = send::send(cfg, c, dest, &who, &words, picture).await;
        if let Err(e) = after(app, cfg, home, c, tries + 1, &ids, at, done) {
            eprintln!("channels, home {home}: {e}");
        }
    }))
    .await;
    Ok(())
}

#[allow(clippy::too_many_arguments)]
fn after(app: &App, cfg: &Config, home: i64, c: &Channel, tries: i64, ids: &str, at: i64, done: Result<(), String>) -> Res<()> {
    let (state, due) = match &done {
        Ok(()) => ("sent", at),
        Err(_) if tries < 3 => ("waiting", at + if tries == 1 { 60 } else { 300 }),
        Err(_) => ("failed", at),
    };
    app.db().execute(&format!("UPDATE outbox SET state=?, tries=?, due=? WHERE id IN ({ids})"), params![state, tries, due])?;
    if let (Err(e), "failed") = (done, state) {
        let kind = title(&c.kind);
        app.home(home)?.log(&cfg.scrub(format!("{kind}: a message did not go after three tries: {e}")));
    }
    Ok(())
}

pub(crate) fn title(kind: &str) -> &'static str {
    match kind {
        "telegram" => "Telegram",
        "ntfy" => "ntfy",
        "discord" => "Discord",
        "slack" => "Slack",
        "pushover" => "Pushover",
        "webhook" => "Webhook / Home Assistant",
        "email" => "Email",
        _ => "Channel",
    }
}

/// What was on its way when the Hub stopped is not sent again.
pub fn recover(app: &App) {
    let homes: HashMap<i64, i64> = {
        let db = app.db();
        let found = db.prepare("SELECT home, COUNT(*) FROM outbox WHERE state='sending' GROUP BY home").and_then(|mut q| {
            q.query_map([], |r| Ok((r.get(0)?, r.get(1)?)))?.collect()
        });
        let _ = db.execute("UPDATE outbox SET state='lost' WHERE state='sending'", []);
        // A month back from the newest, so a jumping clock forgets nothing of today.
        let _ = db.execute("DELETE FROM outbox WHERE state IN ('sent','failed','lost') AND at<(SELECT MAX(at) FROM outbox)-?", [30 * 86400]);
        found.unwrap_or_default()
    };
    for home in homes.keys() {
        if let Ok(h) = app.home(*home) {
            h.log("A message was on its way when the Hub stopped. It may not have arrived.");
        }
    }
}

/// A home that is deleted takes its channels with it.
pub(crate) fn forget(app: &App, home: i64) -> Res<()> {
    update(app, |cfg| cfg.channels.retain(|c| c.home != home))?;
    app.db().execute("DELETE FROM outbox WHERE home=?", [home])?;
    Ok(())
}

pub async fn run(app: App) {
    recover(&app);
    // One poller a Telegram bot. They end when this future is dropped.
    let mut pollers = tokio::task::JoinSet::new();
    let mut running: HashMap<u32, tokio::task::AbortHandle> = HashMap::new();
    loop {
        run_once(&app, now()).await;
        while pollers.try_join_next().is_some() {}
        running.retain(|_, h| !h.is_finished());
        for c in load(&app).unwrap_or_default().channels.iter().filter(|c| c.kind == "telegram") {
            running.entry(c.id).or_insert_with(|| pollers.spawn(talk::poll(app.clone(), c.id)));
        }
        tokio::select! {
            _ = app.channels().wake.notified() => {}
            _ = tokio::time::sleep(Duration::from_secs(3)) => {}
        }
    }
}
