//! Ringtones for his guitar: local `rtttl/` folder library + live `rtttl.com` search.

use crate::app::App;
use crate::store::Res;
use std::path::PathBuf;

/// The text as one line, if the stick can play it. The rules are those of `core/song.cpp`.
pub fn clean(text: &str) -> Option<String> {
    let text = text.trim().replace(['\r', '\n', '\t'], " ");
    let (name, rest) = text.split_once(':')?;
    // Normalize 64th-note durations (used on rtttl.com) to 32nd notes so core/song.cpp plays them cleanly.
    let mut compact = format!("{name}:{}", rest.replace(' ', "")).replace(",64", ",32").replace(":64", ":32");
    if compact.len() > 511 {
        // Trim cleanly at a note comma boundary so long tunes play their intro cleanly on the stick.
        if let Some(cut) = compact[..511].rfind(',') {
            compact.truncate(cut);
        }
    }
    (playable(&compact)?).then_some(compact)
}

/// Resolves the `rtttl/` folder: `RTTTL_DIR` env var, then `<data_dir>/rtttl`, then `./rtttl`.
pub fn folder(app: &App) -> PathBuf {
    if let Ok(env) = std::env::var("RTTTL_DIR") {
        if !env.trim().is_empty() {
            return PathBuf::from(env);
        }
    }
    let in_data = app.dir().join("rtttl");
    if in_data.is_dir() {
        return in_data;
    }
    let local = PathBuf::from("rtttl");
    if local.is_dir() {
        return local;
    }
    in_data
}

/// Loads all valid `.rtttl` / `.txt` tunes from the local `rtttl/` folder (capped at 200 files).
pub fn library(app: &App) -> Vec<(String, String, String)> {
    let dir = folder(app);
    let Ok(rd) = std::fs::read_dir(&dir) else { return Vec::new() };
    let mut files: Vec<_> = rd
        .flatten()
        .map(|e| e.path())
        .filter(|p| p.is_file() && matches!(p.extension().and_then(|e| e.to_str()), Some("rtttl" | "txt")))
        .collect();
    files.sort();
    let mut out = Vec::new();
    for path in files.into_iter().take(200) {
        let Ok(raw) = std::fs::read_to_string(&path) else { continue };
        let Some(line) = raw.lines().find(|l| l.contains(':')) else { continue };
        let Some(cleaned) = clean(line) else { continue };
        let fname = path.file_name().and_then(|s| s.to_str()).unwrap_or("tune.rtttl").to_string();
        let title = cleaned.split(':').next().unwrap_or(&fname).trim().to_string();
        out.push((fname, title, cleaned));
    }
    out
}

/// Saves a validated RTTTL tune into `<folder>/<slug>.rtttl` so it stays in the local library.
pub fn save_to_folder(app: &App, slug: &str, rtttl: &str) -> Res<String> {
    let cleaned = clean(rtttl).ok_or("not a playable RTTTL tune")?;
    let safe: String = slug.chars().filter(|c| c.is_ascii_alphanumeric() || *c == '-' || *c == '_').take(48).collect();
    let fname = format!("{}.rtttl", if safe.is_empty() { "tune" } else { &safe });
    let dir = folder(app);
    std::fs::create_dir_all(&dir)?;
    std::fs::write(dir.join(&fname), format!("{cleaned}\n"))?;
    Ok(fname)
}

fn unescape_attr(s: &str) -> String {
    s.replace("&amp;", "&").replace("&quot;", "\"").replace("&#39;", "'").replace("&lt;", "<").replace("&gt;", ">")
}

/// Searches `rtttl.com/ringtones/` (or a custom base URL in tests) for playable RTTTL tunes.
pub async fn search_online(query: &str, base_url: &str) -> Res<Vec<(String, String, String)>> {
    let q = query.trim();
    let enc: String = q.bytes().map(|b| if b.is_ascii_alphanumeric() || b == b'-' || b == b'_' { (b as char).to_string() } else if b == b' ' { "+".into() } else { format!("%{b:02X}") }).collect();
    let url = if enc.is_empty() {
        format!("{}/ringtones/?sort=popular", base_url.trim_end_matches('/'))
    } else {
        format!("{}/ringtones/?q={enc}&sort=popular", base_url.trim_end_matches('/'))
    };
    let client = reqwest::Client::builder().timeout(std::time::Duration::from_secs(8)).user_agent("M5PetStick-Hub/2.1").build()?;
    let body = client.get(&url).send().await?.text().await?;
    let mut out = Vec::new();
    let mut rest = body.as_str();
    while let Some(pos) = rest.find(r#"data-rtttl=""#) {
        rest = &rest[pos + 12..];
        let Some(end) = rest.find('"') else { break };
        let raw = unescape_attr(&rest[..end]);
        rest = &rest[end + 1..];
        let slug = rest
            .find(r#"data-played-url="/ringtones/"#)
            .and_then(|p| {
                let s = &rest[p + 28..];
                s.find("/played").map(|e| s[..e].to_string())
            })
            .unwrap_or_else(|| raw.split(':').next().unwrap_or("tune").to_ascii_lowercase());
        if let Some(cleaned) = clean(&raw) {
            let title = cleaned.split(':').next().unwrap_or(&slug).trim().to_string();
            if !out.iter().any(|(s, _, _): &(String, String, String)| s == &slug) {
                out.push((slug, title, cleaned));
            }
        }
        if out.len() >= 20 {
            break;
        }
    }
    Ok(out)
}

fn playable(text: &str) -> Option<bool> {
    // 511 is the room on the stick
    if text.len() > 511 || !text.bytes().all(|b| (32..127).contains(&b)) {
        return None;
    }
    let low = text.to_ascii_lowercase();
    let mut parts = low.splitn(3, ':');
    let (_name, head, notes) = (parts.next()?, parts.next()?, parts.next()?);
    let length = |d: u32| matches!(d, 1 | 2 | 4 | 8 | 16 | 32);
    let octave = |o: u32| (3..=8).contains(&o);
    let (mut len, mut oct, mut bpm) = (4, 6, 63);
    for set in head.split_terminator(',') {
        let (k, v) = set.split_once('=')?;
        let v: u32 = v.parse().ok()?;
        match k {
            "d" if length(v) => len = v,
            "o" if octave(v) => oct = v,
            "b" if (25..=900).contains(&v) => bpm = v,
            _ => return None,
        }
    }
    let (mut count, mut total, mut sounds) = (0, 0.0_f32, false);
    for note in notes.split_terminator(',') {
        let mut rest = note;
        let number = |rest: &mut &str| {
            let n = rest.len() - rest.trim_start_matches(|c: char| c.is_ascii_digit()).len();
            let (digits, after) = rest.split_at(n);
            *rest = after;
            (n > 0).then(|| digits.parse().unwrap_or(9999))
        };
        let eat = |rest: &mut &str, c: char| rest.strip_prefix(c).map(|after| *rest = after).is_some();
        let d: u32 = number(&mut rest).unwrap_or(len);
        let c = rest.chars().next()?;
        if !length(d) || !"abcdefghp".contains(c) {
            return None;
        }
        rest = &rest[1..];
        eat(&mut rest, '#');
        let mut dot = eat(&mut rest, '.');
        let o = number(&mut rest).unwrap_or(oct);
        dot |= eat(&mut rest, '.');
        if !octave(o) || !rest.is_empty() {
            return None;
        }
        count += 1;
        total += (240000.0 / bpm as f32 / d as f32 * if dot { 1.5 } else { 1.0 }).min(60000.0);
        sounds |= c != 'p';
    }
    Some(sounds && count <= 160 && (1000.0..=90000.0).contains(&total))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn takes_what_the_stick_takes() {
        for good in ["x:d=4,o=5,b=120:a4,8p,c#.,d.6,2h", " X : D=8, O=4 , B=60 :\r\n C , E,G, C5\n"] {
            assert!(clean(good).is_some(), "{good}");
        }
        let many = format!("x:d=32,b=400:a{}", ",a".repeat(159));
        assert!(clean(&many).is_some());
        let long = format!("x{}:c,d,e,f,g", "y".repeat(520));
        for bad in ["", "hello", "x:c", "x:d=3:c,d,e,f", "x:b=1:c", "x::i,d,e,f", "x::c9,d,e,f", "x::p,p,p,p", "é::c,d,e,f", &format!("{many},a"), &long] {
            assert!(clean(bad).is_none(), "{bad}");
        }
    }
}
