//! What is kept. `shared.db` knows which homes there are; each home has a folder of its own.
//! A `Home` is handed one folder and has no way to reach another.

use rusqlite::{params, Connection, OptionalExtension};
use serde_json::Value;
use std::path::{Path, PathBuf};
use std::time::Duration;

pub const W: u32 = 240;
pub const H: u32 = 135;
pub const SHOT_BYTES: usize = (W * H * 2) as usize;
const SAVES_KEPT: i64 = 30;

pub type Res<T> = Result<T, Box<dyn std::error::Error + Send + Sync>>;

pub fn now() -> i64 {
    std::time::SystemTime::now().duration_since(std::time::UNIX_EPOCH).map_or(0, |d| d.as_secs() as i64)
}

pub fn open_db(path: &Path, schema: &str) -> Res<Connection> {
    let db = Connection::open(path)?;
    db.busy_timeout(Duration::from_secs(5))?;
    db.execute_batch("PRAGMA journal_mode=WAL; PRAGMA foreign_keys=ON;")?;
    db.execute_batch(schema)?;
    Ok(db)
}

const HOME: &str = "
CREATE TABLE IF NOT EXISTS pets(gen INTEGER PRIMARY KEY, uid INTEGER UNIQUE, name TEXT, stage TEXT, first INTEGER, last INTEGER, state TEXT);
CREATE TABLE IF NOT EXISTS news(id INTEGER PRIMARY KEY, at INTEGER, gen INTEGER, n INTEGER, what TEXT, line TEXT, place TEXT, shot INTEGER);
CREATE INDEX IF NOT EXISTS news_at ON news(at);
CREATE TABLE IF NOT EXISTS shots(id INTEGER PRIMARY KEY, gen INTEGER, seq INTEGER, sum INTEGER, at INTEGER, stamp TEXT, who INTEGER,
  place TEXT, line TEXT, album TEXT, hidden INTEGER DEFAULT 0, gone INTEGER DEFAULT 0, UNIQUE(seq, sum));
CREATE TABLE IF NOT EXISTS saves(id INTEGER PRIMARY KEY, at INTEGER, day TEXT, hex TEXT, why TEXT);
CREATE TABLE IF NOT EXISTS kv(k TEXT PRIMARY KEY, v TEXT);
CREATE TABLE IF NOT EXISTS trees(gen INTEGER, day TEXT, n INTEGER, data TEXT, PRIMARY KEY(gen,day));
CREATE TABLE IF NOT EXISTS stats(gen INTEGER, hour INTEGER, v TEXT, PRIMARY KEY(gen,hour));
";

/// What the stick says he feels, in the order it is kept.
pub const FEELINGS: [&str; 6] = ["hunger", "tired", "bored", "cuddle", "lonely", "bond"];
const STATS_KEPT: i64 = 90 * 86400;

pub struct Sample {
    pub at: i64,
    pub v: [i64; 6],
}

pub struct Home {
    dir: PathBuf,
    db: Connection,
}

pub struct Pet {
    pub gen: i64,
    pub name: String,
    pub stage: String,
    pub first: i64,
    pub last: i64,
    pub state: Value,
}

pub struct News {
    pub at: i64,
    pub gen: i64,
    pub what: String,
    pub line: String,
    pub place: String,
}

#[derive(Clone)]
pub struct Picture {
    pub id: i64,
    pub gen: i64,
    pub at: i64,
    pub who: i64,
    pub place: String,
    pub line: String,
    pub album: String,
    pub hidden: bool,
}

pub struct Save {
    pub id: i64,
    pub at: i64,
    pub why: String,
}

/// His tree as it was one night. `n` is the day of his life then.
pub struct Night {
    pub day: String,
    pub n: i64,
    pub data: String,
}

/// A shot as the stick describes it, before its pixels arrive.
#[derive(Clone)]
pub struct Shot {
    pub seq: u32,
    pub sum: u32,
    pub stamp: String,
    pub who: i64,
}

impl Home {
    pub fn open(dir: &Path) -> Res<Home> {
        std::fs::create_dir_all(dir.join("pictures"))?;
        let db = open_db(&dir.join("home.db"), HOME)?;
        Ok(Home { dir: dir.to_path_buf(), db })
    }

    pub fn get(&self, k: &str) -> Res<Option<String>> {
        Ok(self.db.query_row("SELECT v FROM kv WHERE k=?", [k], |r| r.get(0)).optional()?)
    }

    pub fn set(&self, k: &str, v: Option<&str>) -> Res<()> {
        match v {
            Some(v) => self.db.execute("INSERT INTO kv VALUES(?,?) ON CONFLICT(k) DO UPDATE SET v=excluded.v", [k, v])?,
            None => self.db.execute("DELETE FROM kv WHERE k=?", [k])?,
        };
        Ok(())
    }

    /// `uid` is the pet's own number. `gen` is what the stick counts, and a new stick counts
    /// from 0 again: a pet not seen before never takes the place of another.
    pub fn saw(&self, uid: i64, gen: i64, name: &str, stage: &str, state: &Value) -> Res<()> {
        let uid = (uid > 0).then_some(uid);
        let known: Option<i64> =
            self.db.query_row("SELECT gen FROM pets WHERE uid=?", [uid], |r| r.get(0)).optional()?;
        let gen = match known {
            Some(g) => g,
            None => self.db.query_row(
                "SELECT CASE WHEN EXISTS(SELECT 1 FROM pets WHERE gen=?1 AND uid IS NOT ?2)
                 THEN (SELECT MAX(gen)+1 FROM pets) ELSE ?1 END",
                params![gen, uid],
                |r| r.get(0),
            )?,
        };
        let custom = self.get(&format!("name:{gen}"))?;
        let shown = custom.as_deref().unwrap_or(name);
        self.db.execute(
            "INSERT INTO pets VALUES(?1,?6,?2,?3,?4,?4,?5) ON CONFLICT(gen) DO UPDATE SET name=?2, stage=?3, last=?4, state=?5",
            params![gen, shown, stage, now(), state.to_string(), uid],
        )?;
        self.keep_stats(gen, now(), state)?;
        Ok(())
    }

    /// One sample an hour, the last one wins; three months of them. An older stick sends none.
    pub fn keep_stats(&self, gen: i64, at: i64, state: &Value) -> Res<()> {
        if state["bond"].as_i64().is_none() {
            return Ok(());
        }
        let v = FEELINGS.map(|k| state[k].as_i64().unwrap_or(0).clamp(0, 100));
        self.db.execute(
            "INSERT INTO stats VALUES(?1,?2,?3) ON CONFLICT(gen,hour) DO UPDATE SET v=?3",
            params![gen, at - at.rem_euclid(3600), serde_json::to_string(&v)?],
        )?;
        self.db.execute("DELETE FROM stats WHERE hour < ?", [now() - STATS_KEPT])?;
        Ok(())
    }

    /// Oldest first.
    pub fn stats(&self, gen: i64, since: i64) -> Res<Vec<Sample>> {
        let mut q = self.db.prepare("SELECT hour,v FROM stats WHERE gen=? AND hour>=? ORDER BY hour")?;
        let rows = q.query_map([gen, since], |r| Ok((r.get::<_, i64>(0)?, r.get::<_, String>(1)?)))?.collect::<Result<Vec<_>, _>>()?;
        rows.into_iter().map(|(at, v)| Ok(Sample { at, v: serde_json::from_str(&v)? })).collect()
    }

    /// Rename the current pet; remembered across future stick syncs.
    pub fn rename(&self, name: &str) -> Res<String> {
        let clean: String = name.chars().filter(|c| !c.is_control()).collect::<String>().trim().chars().take(24).collect();
        if clean.is_empty() {
            return Err("name cannot be empty".into());
        }
        let gen = self.gen()?;
        self.set(&format!("name:{gen}"), Some(&clean))?;
        self.db.execute("UPDATE pets SET name=? WHERE gen=?", params![clean, gen])?;
        Ok(clean)
    }

    fn pet_row(r: &rusqlite::Row) -> rusqlite::Result<Pet> {
        let state: String = r.get(6)?;
        Ok(Pet {
            gen: r.get(0)?,
            name: r.get(2)?,
            stage: r.get(3)?,
            first: r.get(4)?,
            last: r.get(5)?,
            state: serde_json::from_str(&state).unwrap_or(Value::Null),
        })
    }

    /// The one who lives there now first, then those before him.
    pub fn pets(&self) -> Res<Vec<Pet>> {
        let mut q = self.db.prepare("SELECT * FROM pets ORDER BY last DESC, gen DESC")?;
        let rows = q.query_map([], Self::pet_row)?.collect::<Result<_, _>>()?;
        Ok(rows)
    }

    pub fn pet(&self) -> Res<Option<Pet>> {
        Ok(self.pets()?.into_iter().next())
    }

    /// Which of the pets here has this number; 0, a pet with none, is the one here now.
    pub fn gen_of(&self, uid: i64) -> Res<Option<i64>> {
        if uid == 0 {
            return Ok(Some(self.gen()?));
        }
        Ok(self.db.query_row("SELECT gen FROM pets WHERE uid=?", [uid], |r| r.get(0)).optional()?)
    }

    /// One tree a night, kept for good: the last of a day wins.
    pub fn keep_tree(&self, gen: i64, day: &str, n: i64, data: &str) -> Res<()> {
        self.db.execute(
            "INSERT INTO trees VALUES(?1,?2,?3,?4) ON CONFLICT(gen,day) DO UPDATE SET n=?3, data=?4",
            params![gen, day, n, data],
        )?;
        Ok(())
    }

    /// Oldest first.
    pub fn trees(&self, gen: i64) -> Res<Vec<Night>> {
        let mut q = self.db.prepare("SELECT day,n,data FROM trees WHERE gen=? ORDER BY day")?;
        let rows = q.query_map([gen], |r| Ok(Night { day: r.get(0)?, n: r.get(1)?, data: r.get(2)? }))?.collect::<Result<_, _>>()?;
        Ok(rows)
    }

    fn gen(&self) -> Res<i64> {
        Ok(self.db.query_row("SELECT IFNULL((SELECT gen FROM pets ORDER BY last DESC, gen DESC LIMIT 1),0)", [], |r| r.get(0))?)
    }

    /// `n` is the stick's own count; 0 for news that has none. Sent twice, kept once.
    pub fn add_news(&self, at: i64, n: i64, what: &str, line: &str, place: &str, shot: i64, album: &str) -> Res<()> {
        if n > 0 {
            let seen: i64 = self.db.query_row(
                "SELECT COUNT(*) FROM news WHERE n=?1 AND what=?2 AND abs(at-?3) < 600",
                params![n, what, at],
                |r| r.get(0),
            )?;
            if seen > 0 {
                return Ok(());
            }
        }
        self.db.execute(
            "INSERT INTO news(at,gen,n,what,line,place,shot) VALUES(?,?,?,?,?,?,?)",
            params![at, self.gen()?, n, what, line, place, shot],
        )?;
        if shot > 0 {
            // the picture may be here already
            self.db.execute("UPDATE shots SET place=?, line=?, album=? WHERE seq=? AND abs(at-?) < 600", params![place, line, album, shot, at])?;
            self.set(&format!("shot:{shot}"), Some(&serde_json::json!([at, place, line, album]).to_string()))?;
        }
        Ok(())
    }

    pub fn history(&self, find: &str, limit: i64) -> Res<Vec<News>> {
        let like = format!("%{}%", find.replace(['%', '_'], ""));
        let mut q = self.db.prepare(
            "SELECT at,gen,what,line,place FROM news WHERE what LIKE ?1 OR line LIKE ?1 OR place LIKE ?1 ORDER BY at DESC, id DESC LIMIT ?2",
        )?;
        let rows = q
            .query_map(params![like, limit], |r| {
                Ok(News { at: r.get(0)?, gen: r.get(1)?, what: r.get(2)?, line: r.get(3)?, place: r.get(4)? })
            })?
            .collect::<Result<_, _>>()?;
        Ok(rows)
    }

    /// What people wrote to him, gone for good.
    pub fn forget_written(&self) -> Res<()> {
        self.db.execute("DELETE FROM news WHERE what='wrote'", [])?;
        Ok(())
    }

    pub fn has_shot(&self, seq: u32, sum: u32) -> Res<bool> {
        let n: i64 = self.db.query_row("SELECT COUNT(*) FROM shots WHERE seq=? AND sum=?", [seq, sum], |r| r.get(0))?;
        Ok(n > 0)
    }

    /// Pixels as the stick holds them: RGB565, low byte first.
    pub fn add_shot(&mut self, s: &Shot, pixels: &[u8]) -> Res<i64> {
        if pixels.len() != SHOT_BYTES {
            return Err("a picture of the wrong size".into());
        }
        let mut rgb = Vec::with_capacity((W * H * 3) as usize);
        for p in pixels.chunks_exact(2) {
            let v = u16::from_le_bytes([p[0], p[1]]) as u32;
            rgb.extend([(v >> 11) * 255 / 31, (v >> 5 & 63) * 255 / 63, (v & 31) * 255 / 31].map(|c| c as u8));
        }
        let at = now();
        let note: Option<Value> = self.get(&format!("shot:{}", s.seq))?.and_then(|v| serde_json::from_str(&v).ok());
        let word = |i: usize| note.as_ref().and_then(|v| v[i].as_str()).unwrap_or("").to_string();
        let gen = self.gen()?;
        let tx = self.db.transaction()?;
        tx.execute(
            "INSERT INTO shots(gen,seq,sum,at,stamp,who,place,line,album) VALUES(?,?,?,?,?,?,?,?,?)",
            params![gen, s.seq, s.sum, at, s.stamp, s.who, word(1), word(2), word(3)],
        )?;
        let id = tx.last_insert_rowid();
        let file = std::fs::File::create(self.dir.join(format!("pictures/{id}.png")))?;
        let mut enc = png::Encoder::new(std::io::BufWriter::new(file), W, H);
        enc.set_color(png::ColorType::Rgb);
        enc.set_depth(png::BitDepth::Eight);
        enc.write_header()?.write_image_data(&rgb)?;
        tx.commit()?;
        Ok(id)
    }

    /// Newest first, without the deleted ones. `album`: adventures, friends, discoveries, or none for all.
    pub fn pictures(&self, album: Option<&str>) -> Res<Vec<Picture>> {
        let mut q = self.db.prepare(
            "SELECT id,gen,at,who,place,line,album,hidden FROM shots WHERE gone=0 AND (?1 IS NULL OR album=?1) ORDER BY at DESC, seq DESC",
        )?;
        let rows = q
            .query_map([album], |r| {
                Ok(Picture {
                    id: r.get(0)?,
                    gen: r.get(1)?,
                    at: r.get(2)?,
                    who: r.get(3)?,
                    place: r.get(4)?,
                    line: r.get(5)?,
                    album: r.get(6)?,
                    hidden: r.get(7)?,
                })
            })?
            .collect::<Result<_, _>>()?;
        Ok(rows)
    }

    /// A hidden picture is for the owner only.
    pub fn picture_file(&self, id: i64, owner: bool) -> Res<Vec<u8>> {
        let (gone, hidden): (bool, bool) = self.db.query_row("SELECT gone, hidden FROM shots WHERE id=?", [id], |r| Ok((r.get(0)?, r.get(1)?)))?;
        if gone || (hidden && !owner) {
            return Err("not shown".into());
        }
        Ok(std::fs::read(self.dir.join(format!("pictures/{id}.png")))?)
    }

    pub fn hide_picture(&self, id: i64, hidden: bool) -> Res<()> {
        self.db.execute("UPDATE shots SET hidden=? WHERE id=?", params![hidden, id])?;
        Ok(())
    }

    /// The row stays, so it is not fetched from the stick again.
    pub fn delete_picture(&self, id: i64) -> Res<()> {
        self.db.execute("UPDATE shots SET gone=1 WHERE id=?", [id])?;
        let _ = std::fs::remove_file(self.dir.join(format!("pictures/{id}.png")));
        Ok(())
    }

    pub fn add_save(&self, day: &str, hex: &str, why: &str) -> Res<()> {
        self.db.execute("INSERT INTO saves(at,day,hex,why) VALUES(?,?,?,?)", params![now(), day, hex, why])?;
        self.db.execute(// The one asked back is not pruned before it has gone.
            "DELETE FROM saves WHERE id NOT IN (SELECT id FROM saves ORDER BY id DESC LIMIT ?)
             AND id IS NOT (SELECT CAST(v AS INTEGER) FROM kv WHERE k='restore')", [SAVES_KEPT])?;
        Ok(())
    }

    pub fn has_save_of(&self, day: &str) -> Res<bool> {
        let n: i64 = self.db.query_row("SELECT COUNT(*) FROM saves WHERE day=?", [day], |r| r.get(0))?;
        Ok(n > 0)
    }

    pub fn saves(&self) -> Res<Vec<Save>> {
        let mut q = self.db.prepare("SELECT id,at,why FROM saves ORDER BY id DESC")?;
        let rows = q.query_map([], |r| Ok(Save { id: r.get(0)?, at: r.get(1)?, why: r.get(2)? }))?.collect::<Result<_, _>>()?;
        Ok(rows)
    }

    pub fn save_hex(&self, id: i64) -> Res<String> {
        Ok(self.db.query_row("SELECT hex FROM saves WHERE id=?", [id], |r| r.get(0))?)
    }

    pub fn log(&self, line: &str) {
        let mut lines: Vec<(i64, String)> =
            self.get("log").ok().flatten().and_then(|v| serde_json::from_str(&v).ok()).unwrap_or_default();
        lines.push((now(), line.to_string()));
        let drop = lines.len().saturating_sub(50);
        let _ = self.set("log", serde_json::to_string(&lines[drop..]).ok().as_deref());
    }

    /// What was said between him and an AI or a voice, and what came of it: the last 100.
    pub fn talked(&self, what: &str, back: &str) {
        let cut = |s: &str| s.chars().take(400).collect::<String>();
        let mut lines = self.talk_lines().unwrap_or_default();
        lines.push((now(), cut(what), cut(back)));
        let drop = lines.len().saturating_sub(100);
        let _ = self.set("ai_log", serde_json::to_string(&lines[drop..]).ok().as_deref());
    }

    pub fn talk_lines(&self) -> Res<Vec<(i64, String, String)>> {
        Ok(self.get("ai_log")?.and_then(|v| serde_json::from_str(&v).ok()).unwrap_or_default())
    }

    pub fn log_lines(&self) -> Res<Vec<(i64, String)>> {
        Ok(self.get("log")?.and_then(|v| serde_json::from_str(&v).ok()).unwrap_or_default())
    }

    /// A safe copy of the database while it is in use.
    pub fn copy_db(&self, to: &Path) -> Res<()> {
        copy_db(&self.db, to)
    }
}

pub fn copy_db(from: &Connection, to: &Path) -> Res<()> {
    let mut out = Connection::open(to)?;
    rusqlite::backup::Backup::new(from, &mut out)?.run_to_completion(64, Duration::from_millis(5), None)?;
    Ok(())
}
