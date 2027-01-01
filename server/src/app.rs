//! The server's own affairs: homes, passes, codes, the password, who is connected.

use crate::agent::Agent;
use crate::store::{copy_db, now, open_db, Home, Res};
use argon2::password_hash::{rand_core::OsRng, PasswordHash, PasswordHasher, PasswordVerifier, SaltString};
use argon2::Argon2;
use rusqlite::{params, Connection, OptionalExtension};
use serde_json::{json, Value};
use sha2::{Digest, Sha256};
use std::collections::{HashMap, HashSet};
use std::path::{Path, PathBuf};
use std::sync::{Arc, Mutex, MutexGuard};
use tokio::sync::mpsc::UnboundedSender;

const SHARED: &str = "
CREATE TABLE IF NOT EXISTS homes(id INTEGER PRIMARY KEY AUTOINCREMENT, slug TEXT UNIQUE, ord INTEGER, hidden INTEGER DEFAULT 0,
  aside INTEGER DEFAULT 0, claude INTEGER DEFAULT 0, token TEXT, seen INTEGER DEFAULT 0, created INTEGER);
CREATE TABLE IF NOT EXISTS codes(code TEXT PRIMARY KEY, home INTEGER, until INTEGER);
CREATE TABLE IF NOT EXISTS kv(k TEXT PRIMARY KEY, v TEXT);
";
const CODE_LIFE: i64 = 600;
const TRIES: usize = 10; // wrong codes or passwords a minute

#[derive(Clone)]
pub struct HomeRow {
    pub id: i64,
    pub slug: String,
    pub hidden: bool,
    pub aside: bool,
    /// Gets the agent's messages.
    pub claude: bool,
    pub seen: i64,
}

/// What a page or the agent may push to a connected stick.
pub enum Push {
    /// Something waits for him: a setting or a save.
    Look,
    Send(String),
    End,
}

struct Inner {
    dir: PathBuf,
    zone: chrono_tz::Tz,
    shared: Mutex<Connection>,
    online: Mutex<HashMap<i64, (u64, UnboundedSender<Push>)>>,
    sessions: Mutex<HashSet<String>>,
    wrong: Mutex<Vec<i64>>,
    agent: Agent,
    channels: crate::channels::State,
    voice: tokio::sync::Semaphore,
}

#[derive(Clone)]
pub struct App(Arc<Inner>);

pub fn lock<T>(m: &Mutex<T>) -> MutexGuard<'_, T> {
    m.lock().unwrap_or_else(|e| e.into_inner())
}

pub(crate) fn random<const N: usize>() -> Res<[u8; N]> {
    let mut b = [0; N];
    getrandom::fill(&mut b).map_err(|e| e.to_string())?;
    Ok(b)
}

pub(crate) fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

fn hash(token: &str) -> String {
    hex(&Sha256::digest(token.as_bytes()))
}

impl App {
    pub fn open(dir: &Path, zone: chrono_tz::Tz) -> Res<App> {
        std::fs::create_dir_all(dir.join("homes"))?;
        let shared = open_db(&dir.join("shared.db"), &[SHARED, crate::channels::SCHEMA, crate::director::SCHEMA].concat())?;
        Ok(App(Arc::new(Inner {
            dir: dir.to_path_buf(),
            zone,
            shared: Mutex::new(shared),
            online: Default::default(),
            sessions: Default::default(),
            wrong: Default::default(),
            agent: Default::default(),
            channels: Default::default(),
            // Transcribing costs a processor or money: two at a time is plenty.
            voice: tokio::sync::Semaphore::new(2),
        })))
    }

    pub fn agent(&self) -> &Agent {
        &self.0.agent
    }

    pub(crate) fn channels(&self) -> &crate::channels::State {
        &self.0.channels
    }

    /// Recordings being turned into text right now.
    pub(crate) fn voice(&self) -> &tokio::sync::Semaphore {
        &self.0.voice
    }

    pub fn dir(&self) -> &Path {
        &self.0.dir
    }

    pub(crate) fn db(&self) -> MutexGuard<'_, Connection> {
        lock(&self.0.shared)
    }

    /// The day and time where he lives.
    pub fn local(&self, at: i64) -> chrono::DateTime<chrono_tz::Tz> {
        chrono::DateTime::from_timestamp(at, 0).unwrap_or_default().with_timezone(&self.0.zone)
    }

    pub fn get(&self, k: &str) -> Option<String> {
        self.db().query_row("SELECT v FROM kv WHERE k=?", [k], |r| r.get(0)).optional().ok().flatten()
    }

    pub fn set(&self, k: &str, v: Option<&str>) -> Res<()> {
        match v {
            Some(v) => self.db().execute("INSERT INTO kv VALUES(?,?) ON CONFLICT(k) DO UPDATE SET v=excluded.v", [k, v])?,
            None => self.db().execute("DELETE FROM kv WHERE k=?", [k])?,
        };
        Ok(())
    }

    /// The server's own log: the last 50 things done to it.
    pub fn log(&self, line: &str) {
        let mut all = self.log_lines();
        all.push((now(), line.to_string()));
        let drop = all.len().saturating_sub(50);
        let _ = self.set("log", serde_json::to_string(&all[drop..]).ok().as_deref());
    }

    pub fn log_lines(&self) -> Vec<(i64, String)> {
        self.get("log").and_then(|v| serde_json::from_str(&v).ok()).unwrap_or_default()
    }

    // ---- homes ----

    fn rows(&self, more: &str, args: impl rusqlite::Params) -> Res<Vec<HomeRow>> {
        let db = self.db();
        let mut q = db.prepare(&format!("SELECT id,slug,hidden,aside,claude,seen FROM homes {more} ORDER BY ord,id"))?;
        let rows = q
            .query_map(args, |r| {
                Ok(HomeRow { id: r.get(0)?, slug: r.get(1)?, hidden: r.get(2)?, aside: r.get(3)?, claude: r.get(4)?, seen: r.get(5)? })
            })?
            .collect::<Result<_, _>>()?;
        Ok(rows)
    }

    pub fn homes(&self) -> Res<Vec<HomeRow>> {
        self.rows("", [])
    }

    pub fn row(&self, id: i64) -> Res<HomeRow> {
        self.rows("WHERE id=?", [id])?.pop().ok_or_else(|| "no such home".into())
    }

    pub fn by_slug(&self, slug: &str) -> Option<HomeRow> {
        self.rows("WHERE slug=?", [slug]).ok()?.pop()
    }

    fn home_dir(&self, id: i64) -> PathBuf {
        self.0.dir.join(format!("homes/{id}"))
    }

    pub fn home(&self, id: i64) -> Res<Home> {
        Home::open(&self.home_dir(id))
    }

    /// The first time he says his name, his page takes it.
    pub fn name_home(&self, id: i64, name: &str) -> Res<()> {
        let base: String = name.to_lowercase().chars().filter(|c| c.is_ascii_alphanumeric()).take(16).collect();
        if base.is_empty() || !self.row(id)?.slug.starts_with("new-") {
            return Ok(());
        }
        let db = self.db();
        for n in 1..100 {
            let slug = if n == 1 { base.clone() } else { format!("{base}-{n}") };
            if db.execute("UPDATE OR IGNORE homes SET slug=? WHERE id=?", params![slug, id])? == 1 {
                break;
            }
        }
        Ok(())
    }

    pub fn seen(&self, id: i64) {
        let _ = self.db().execute("UPDATE homes SET seen=? WHERE id=?", params![now(), id]);
    }

    pub fn set_order(&self, ids: &[i64]) -> Res<()> {
        for (i, id) in ids.iter().enumerate() {
            self.db().execute("UPDATE homes SET ord=? WHERE id=?", params![i as i64, id])?;
        }
        Ok(())
    }

    pub fn set_flags(&self, id: i64, hidden: bool, claude: bool) -> Res<()> {
        self.db().execute("UPDATE homes SET hidden=?, claude=? WHERE id=?", params![hidden, claude, id])?;
        Ok(())
    }

    pub fn set_aside(&self, id: i64, aside: bool) -> Res<()> {
        self.db().execute("UPDATE homes SET aside=? WHERE id=?", params![aside, id])?;
        if aside {
            self.push(id, Push::End);
        }
        Ok(())
    }

    /// Only a home already put aside, and only with its name typed.
    pub fn delete_home(&self, id: i64, name: &str) -> Res<()> {
        let row = self.row(id)?;
        if !row.aside || name != row.slug {
            return Err("put it aside first, and type its name".into());
        }
        self.db().execute("DELETE FROM codes WHERE home=?", [id])?;
        self.db().execute("DELETE FROM homes WHERE id=?", [id])?;
        crate::channels::forget(self, id)?;
        std::fs::remove_dir_all(self.home_dir(id))?;
        Ok(())
    }

    // ---- pairing ----

    fn slowed(&self) -> bool {
        let mut w = lock(&self.0.wrong);
        w.retain(|t| *t > now() - 60);
        w.len() >= TRIES
    }

    fn wrong(&self) {
        lock(&self.0.wrong).push(now());
    }

    /// A code to type in the stick. `home`: the home a new stick takes over, or none for a new one.
    pub fn new_code(&self, home: Option<i64>) -> Res<String> {
        const LETTERS: &[u8] = b"ABCDEFGHJKLMNPQRSTUVWXYZ23456789"; // no O, 0, I, 1
        let mut code: String = random::<8>()?.iter().map(|b| LETTERS[*b as usize % 32] as char).collect();
        code.insert(4, '-');
        let db = self.db();
        db.execute("DELETE FROM codes WHERE until < ?", [now()])?;
        db.execute("INSERT OR REPLACE INTO codes VALUES(?,?,?)", params![code, home, now() + CODE_LIFE])?;
        Ok(code)
    }

    /// The stick's pass. It says which home; the stick never does.
    pub fn pair(&self, code: &str) -> Result<String, bool> {
        if self.slowed() {
            return Err(true);
        }
        let found: Option<Option<i64>> = self
            .db()
            .query_row("SELECT home FROM codes WHERE code=? AND until>=?", params![code.to_uppercase(), now()], |r| r.get(0))
            .optional()
            .map_err(|_| false)?;
        let Some(home) = found else {
            self.wrong();
            return Err(false);
        };
        let token = hex(&random::<32>().map_err(|_| false)?);
        let id = {
            let db = self.db();
            db.execute("DELETE FROM codes WHERE code=?", [code.to_uppercase()]).map_err(|_| false)?;
            match home {
                Some(id) => {
                    db.execute("UPDATE homes SET token=?, aside=0 WHERE id=?", params![hash(&token), id]).map_err(|_| false)?;
                    id
                }
                None => {
                    // The agent's messages go to the first home only, until you tick others.
                    db.execute(
                        "INSERT INTO homes(slug,ord,claude,token,created) VALUES(hex(randomblob(8)),
                         (SELECT IFNULL(MAX(ord),0)+1 FROM homes), (SELECT COUNT(*)=0 FROM homes), ?, ?)",
                        params![hash(&token), now()],
                    )
                    .map_err(|_| false)?;
                    let id = db.last_insert_rowid();
                    db.execute("UPDATE homes SET slug='new-'||id WHERE id=?", [id]).map_err(|_| false)?;
                    id
                }
            }
        };
        self.push(id, Push::End);
        self.home(id).map_err(|_| false)?;
        Ok(token)
    }

    pub fn home_of(&self, token: &str) -> Option<i64> {
        self.db()
            .query_row("SELECT id FROM homes WHERE token=? AND aside=0", [hash(token)], |r| r.get(0))
            .optional()
            .ok()
            .flatten()
    }

    // ---- the password ----

    pub fn has_password(&self) -> bool {
        self.get("password").is_some()
    }

    pub fn set_password(&self, p: &str) -> Res<()> {
        if p.len() < 8 {
            return Err("at least 8 characters".into());
        }
        let salt = SaltString::generate(&mut OsRng);
        let h = Argon2::default().hash_password(p.as_bytes(), &salt).map_err(|e| e.to_string())?.to_string();
        self.set("password", Some(&h))?;
        lock(&self.0.sessions).clear();
        Ok(())
    }

    /// A session, if the password is right. The first password given is the one.
    pub fn login(&self, p: &str) -> Option<String> {
        if self.slowed() {
            return None;
        }
        match self.get("password") {
            None => self.set_password(p).ok()?,
            Some(h) => {
                let ok = PasswordHash::new(&h).is_ok_and(|h| Argon2::default().verify_password(p.as_bytes(), &h).is_ok());
                if !ok {
                    self.wrong();
                    return None;
                }
            }
        }
        let s = hex(&random::<32>().ok()?);
        lock(&self.0.sessions).insert(s.clone());
        Some(s)
    }

    pub fn logged_in(&self, session: &str) -> bool {
        lock(&self.0.sessions).contains(session)
    }

    pub fn logout(&self, session: &str) {
        lock(&self.0.sessions).remove(session);
    }

    // ---- who is connected ----

    pub fn online(&self, id: i64) -> bool {
        lock(&self.0.online).contains_key(&id)
    }

    pub fn join(&self, id: i64, link: u64, tx: UnboundedSender<Push>) {
        if let Some((_, old)) = lock(&self.0.online).insert(id, (link, tx)) {
            let _ = old.send(Push::End);
        }
    }

    pub fn leave(&self, id: i64, link: u64) {
        let mut online = lock(&self.0.online);
        if online.get(&id).is_some_and(|(l, _)| *l == link) {
            online.remove(&id);
        }
    }

    pub fn push(&self, id: i64, p: Push) {
        if let Some((_, tx)) = lock(&self.0.online).get(&id) {
            let _ = tx.send(p);
        }
    }

    /// Changed on the page. It waits for him, and the newest change wins.
    pub fn change_setting(&self, id: i64, change: Value) -> Res<()> {
        let home = self.home(id)?;
        let mut pending: Value = home.get("set")?.and_then(|v| serde_json::from_str(&v).ok()).unwrap_or(json!({}));
        for (k, v) in change.as_object().ok_or("not settings")? {
            pending[k] = v.clone();
        }
        pending["at"] = json!(now());
        home.set("set", Some(&pending.to_string()))?;
        self.push(id, Push::Look);
        Ok(())
    }

    /// Put a save back on his stick. It is sent once what he has now is saved.
    pub fn restore(&self, id: i64, save: i64) -> Res<()> {
        let home = self.home(id)?;
        home.save_hex(save)?;
        home.set("restore", Some(&save.to_string()))?;
        self.push(id, Push::Look);
        Ok(())
    }

    /// A ringtone for his guitar, "" to forget it. It waits for him like a setting.
    pub fn change_tune(&self, id: i64, text: &str) -> Res<()> {
        self.home(id)?.set("tune", Some(text))?;
        self.push(id, Push::Look);
        Ok(())
    }

    // ---- all of it, as one file ----

    /// Every database and picture. The disk can be lost and this puts it all back.
    /// Everything, as one tar file. Written to disk, never held in memory.
    pub fn full_backup(&self, to: &Path) -> Res<()> {
        let tmp = self.0.dir.join(format!("backup-{}", hex(&random::<6>()?)));
        std::fs::create_dir_all(&tmp)?;
        let out = (|| -> Res<()> {
            let mut tar = tar::Builder::new(std::fs::File::create(to)?);
            copy_db(&self.db(), &tmp.join("shared.db"))?;
            tar.append_path_with_name(tmp.join("shared.db"), "shared.db")?;
            for h in self.homes()? {
                let dir = self.home_dir(h.id);
                let copy = tmp.join(format!("{}.db", h.id));
                let name = format!("homes/{}/home.db", h.id);
                match self.home(h.id).and_then(|home| home.copy_db(&copy)) {
                    Ok(()) => tar.append_path_with_name(&copy, name)?,
                    Err(_) => tar.append_path_with_name(dir.join("home.db"), name)?, // broken: take it as it is
                }
                if dir.join("pictures").is_dir() {
                    tar.append_dir_all(format!("homes/{}/pictures", h.id), dir.join("pictures"))?;
                }
            }
            tar.into_inner()?.sync_all()?;
            Ok(())
        })();
        let _ = std::fs::remove_dir_all(&tmp);
        out
    }

    /// The nightly copy: `petstick-<day>.tar` in `into`, the newest seven kept.
    pub fn nightly(&self, into: &Path, day: &str) -> Res<()> {
        let file = into.join(format!("petstick-{day}.tar"));
        if file.exists() {
            return Ok(());
        }
        let part = into.join("petstick.part");
        self.full_backup(&part)?;
        std::fs::rename(part, file)?;
        let mut old: Vec<_> = std::fs::read_dir(into)?
            .filter_map(|e| Some(e.ok()?.path()))
            .filter(|p| p.file_name().and_then(|n| n.to_str()).is_some_and(|n| n.starts_with("petstick-") && n.ends_with(".tar")))
            .collect();
        old.sort();
        for p in old.iter().rev().skip(7) {
            std::fs::remove_file(p)?;
        }
        Ok(())
    }
}
