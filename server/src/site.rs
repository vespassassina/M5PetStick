//! His own home page: put together from what he likes doing and from his seed, so no two are alike.

use crate::html::esc;
use crate::pages::{answer, gathered, missing, pet_page, shown};
use crate::store::{News, Picture, Res};
use crate::system::Admin;
use crate::App;
use axum::extract::{Path, State};
use axum::response::{Html, IntoResponse, Redirect, Response};

const LAYOUTS: [&str; 6] = ["blog", "sidebar", "magazine", "scrapbook", "terminal", "zine"];
const THEMES: [(&str, &str); 8] = [
    ("paper", "warm brown"),
    ("bubblegum", "bubblegum pink"),
    ("arcade", "arcade green"),
    ("garden", "leaf green"),
    ("ocean", "sea blue"),
    ("sunset", "sunset orange"),
    ("space", "deep violet"),
    ("ink", "plain ink"),
];
const PATTERNS: [&str; 6] = ["plain", "dots", "stripes", "checks", "stars", "zigzag"];
const FRAMES: [&str; 5] = ["solid", "dashed", "double", "block", "soft"];
const GREETINGS: [&str; 3] = ["Welcome to {}'s Home Page!", "You found {}'s Home Page!", "{}'s Very Own Home Page!"];

/// One per taste, in the order of `look::TASTES`: petted, fed, played, place, friend.
/// (layouts he leans to, themes he leans to, his sticker, what he calls it)
const LEANS: [([usize; 3], [usize; 3], &str, &str); 5] = [
    ([3, 0, 1], [1, 0, 6], "heart", "cuddles"),
    ([2, 3, 0], [5, 0, 3], "fruit", "snacks"),
    ([5, 2, 4], [2, 1, 4], "ball", "playing ball"),
    ([1, 2, 5], [4, 3, 6], "peak", "going places"),
    ([4, 1, 3], [6, 7, 5], "pair", "my friends"),
];
const EXTRA_STICKERS: [&str; 5] = ["star", "fish", "flower", "note", "moon"];

#[derive(Debug, PartialEq, Eq, Hash)]
struct Design {
    layout: usize,
    theme: usize,
    pattern: usize,
    frame: usize,
    greeting: usize,
    stickers: [&'static str; 2],
    /// Everything between the greeting and the counter, in his order.
    parts: Vec<&'static str>,
    /// What else the art, film and song are drawn from.
    muse: u64,
}

struct Dice(u64);
impl Dice {
    fn roll(&mut self, most: usize) -> usize {
        // splitmix64
        self.0 = self.0.wrapping_add(0x9E37_79B9_7F4A_7C15);
        let mut z = self.0;
        z = (z ^ (z >> 30)).wrapping_mul(0xBF58_476D_1CE4_E5B9);
        z = (z ^ (z >> 27)).wrapping_mul(0x94D0_49BB_1331_11EB);
        ((z ^ (z >> 31)) % most as u64) as usize
    }
    /// Mostly one of his leanings, now and then anything at all.
    fn lean(&mut self, likes: [usize; 3], all: usize) -> usize {
        if self.roll(4) == 0 { self.roll(all) } else { likes[self.roll(3)] }
    }
}

fn compose(seed: u64, taste: usize, level: usize, take: u64) -> Design {
    let lean = &LEANS[taste % LEANS.len()];
    let mut d = Dice(seed ^ (take << 32) ^ ((level as u64) << 56));
    let layout = d.lean(lean.0, LAYOUTS.len());
    let theme = d.lean(lean.1, THEMES.len());
    let pattern = d.roll(PATTERNS.len());
    let frame = d.roll(FRAMES.len());
    let greeting = d.roll(GREETINGS.len());
    let stickers = [lean.2, EXTRA_STICKERS[d.roll(EXTRA_STICKERS.len())]];
    let mut parts = vec!["about", "art", "photos", "film", "music", "likes", "diary"];
    for i in (1..parts.len()).rev() {
        parts.swap(i, d.roll(i + 1));
    }
    let muse = (d.roll(usize::MAX) as u64) | 1;
    Design { layout, theme, pattern, frame, greeting, stickers, parts, muse }
}

/// 7x7 pixels: `#` his main colour, `+` the second.
fn sticker(name: &str) -> String {
    let rows: [&str; 7] = match name {
        "heart" => [".......", ".##.##.", "#+#####", "#######", ".#####.", "..###..", "...#..."],
        "fruit" => ["....++.", "...+...", ".##+##.", "#######", "#######", "#######", ".##.##."],
        "ball" => ["..###..", ".#+###.", "##+##+#", "#+###+#", "#+##+##", ".###+#.", "..###.."],
        "peak" => [".......", "...+...", "..+++..", "..###..", ".#####.", ".#####.", "#######"],
        "pair" => [".......", ".#...+.", "###.+++", ".#...+.", "###.+++", "#.#.+.+", "......."],
        "fish" => [".......", "..###..", "#.###+.", "######.", "#.####.", "..###..", "......."],
        "flower" => ["..#.#..", ".##+##.", "..+++..", ".##+##.", "..#.#..", "...+...", "..++..."],
        "note" => ["...###.", "...#.#.", "...#.#.", "...#...", ".###...", "####...", ".##...."],
        "moon" => ["..###..", ".##....", "##...+.", "##.....", "##.....", ".##....", "..###.."],
        _ => ["...#...", "...#...", "..+++..", "##+++##", "..+++..", ".##.##.", ".#...#."],
    };
    let mut out = String::from(r#"<svg class="s-sticker" viewBox="0 0 7 7" shape-rendering="crispEdges" aria-hidden="true">"#);
    for (y, row) in rows.iter().enumerate() {
        for (x, c) in row.chars().enumerate().filter(|(_, c)| *c != '.') {
            let fill = if c == '#' { "var(--s-accent)" } else { "var(--s-accent2)" };
            out += &format!(r#"<rect x="{x}" y="{y}" width="1" height="1" style="fill:{fill}"/>"#);
        }
    }
    out + "</svg>"
}

const INKS: [&str; 5] = ["var(--s-accent)", "var(--s-accent2)", "var(--s-line)", "var(--s-bg)", "var(--s-text)"];

fn px(x: usize, y: usize, w: usize, h: usize, fill: &str) -> String {
    format!(r#"<rect x="{x}" y="{y}" width="{w}" height="{h}" style="fill:{fill}"/>"#)
}

fn canvas(w: usize, h: usize, inner: &str, title: &str) -> String {
    format!(r#"<figure class="s-frame"><svg viewBox="0 0 {w} {h}" shape-rendering="crispEdges" role="img" aria-label="{title}">{inner}</svg><figcaption>{title}</figcaption></figure>"#)
}

/// A face mirrored left to right, a quilt folded four ways, or the view from his window.
fn artwork(kind: usize, d: &mut Dice) -> String {
    let mut r = String::new();
    match kind % 3 {
        0 => {
            r += &px(0, 0, 12, 10, INKS[3]);
            let (body, eye) = (d.roll(2), 4 + d.roll(2));
            for y in 1..9 {
                for x in 2..6 {
                    if x >= 4 || d.roll(3) > 0 {
                        r += &px(x, y, 1, 1, INKS[body]);
                        r += &px(11 - x, y, 1, 1, INKS[body]);
                    }
                }
            }
            r += &(px(eye, 3, 1, 2, INKS[4]) + &px(11 - eye, 3, 1, 2, INKS[4]) + &px(5, 6, 2, 1, INKS[4]));
            canvas(12, 10, &r, "Me (I think)")
        }
        1 => {
            for y in 0..5 {
                for x in 0..=y {
                    let ink = INKS[d.roll(4)];
                    for (a, b) in [(x, y), (y, x)] {
                        for (cx, cy) in [(a, b), (9 - a, b), (a, 9 - b), (9 - a, 9 - b)] {
                            r += &px(cx, cy, 1, 1, ink);
                        }
                    }
                }
            }
            canvas(10, 10, &r, "My quilt")
        }
        _ => {
            r += &px(0, 0, 24, 16, INKS[3]);
            r += &px(2 + d.roll(18), 2, 3, 3, INKS[1]);
            let mut high = 6 + d.roll(4);
            for x in 0..24 {
                high = (high + d.roll(3)).saturating_sub(1).clamp(3, 10);
                r += &px(x, 16 - high, 1, high, INKS[0]);
            }
            r += &px(0, 14, 24, 2, INKS[2]);
            canvas(24, 16, &r, "Out my window")
        }
    }
}

/// A short loop of him walking home, paused until someone presses play.
fn film(muse: u64, name: &str) -> String {
    let mut d = Dice(muse ^ 0xF11F);
    let mut r = px(0, 0, 64, 36, "var(--s-bg)");
    r += &format!(r#"<g class="f-sun">{}{}</g>"#, px(6, 5, 6, 8, "var(--s-accent2)"), px(5, 6, 8, 6, "var(--s-accent2)"));
    for (x, y) in [(4 + d.roll(12), 4 + d.roll(6)), (36 + d.roll(18), 2 + d.roll(8))] {
        r += &format!(r#"<g class="f-cloud">{}{}</g>"#, px(x, y + 2, 12, 2, "var(--s-card)"), px(x + 3, y, 5, 2, "var(--s-card)"));
    }
    let mut high = 10;
    for x in (0..64).step_by(4) {
        high = (high + d.roll(5)).saturating_sub(2).clamp(6, 16);
        r += &px(x, 36 - high, 4, high, "var(--s-line)");
    }
    r += &px(0, 31, 64, 5, "var(--s-text)");
    let me = [px(2, 2, 8, 7, "var(--s-accent)"), px(3, 0, 2, 2, "var(--s-accent)"), px(7, 0, 2, 2, "var(--s-accent)"), px(4, 4, 1, 2, "var(--s-bg)"), px(7, 4, 1, 2, "var(--s-bg)")].concat();
    let feet = [px(3, 9, 2, 2, "var(--s-accent)"), px(7, 9, 2, 2, "var(--s-accent)")].concat();
    r += &format!(r#"<g class="f-walk"><g transform="translate(0 20)"><g class="f-hop">{me}</g>{feet}</g></g>"#);
    format!(
        r#"<svg class="s-film" viewBox="0 0 64 36" shape-rendering="crispEdges" role="img" aria-label="A film of {0} walking">{r}</svg>
<button class="btn btn-secondary" type="button" data-film aria-pressed="false">▶ Play</button>"#,
        esc(name)
    )
}

/// Sixteen notes of his own, in ringtone text: a little phrase, said again, then home to C.
fn song(muse: u64) -> String {
    const SCALE: [&str; 8] = ["c", "d", "e", "g", "a", "c6", "d6", "p"];
    let mut d = Dice(muse ^ 0x5049);
    let phrase: Vec<usize> = (0..4).map(|_| d.roll(SCALE.len())).collect();
    let mut notes: Vec<String> = Vec::new();
    for bar in 0..4 {
        for (i, &n) in phrase.iter().enumerate() {
            let n = if bar % 2 == 1 && i > 1 { d.roll(SCALE.len() - 1) } else { n };
            notes.push(SCALE[n].into());
        }
    }
    notes[15] = "2c".into();
    format!("song:d=8,o=5,b={}:{}", 90 + 10 * d.roll(8), notes.join(","))
}

struct Material<'a> {
    name: &'a str,
    slug: &'a str,
    bio: &'a str,
    level: usize,
    pictures: Vec<&'a Picture>,
    diary: Vec<(String, &'a News)>,
    place: Option<&'a str>,
}

fn section(d: &Design, part: &'static str, m: &Material, lean: &str) -> String {
    let (title, inner) = match part {
        "about" => ("About me", format!("<p>{}</p>", esc(m.bio))),
        "art" => {
            let mut dice = Dice(d.muse);
            let first = dice.roll(3);
            let pieces: String = (0..1 + m.level.min(2)).map(|i| artwork(first + i, &mut dice)).collect();
            ("My pixel art", format!(r#"<div class="s-gallery">{pieces}</div>"#))
        }
        "photos" if !m.pictures.is_empty() => {
            let shots: String = m
                .pictures
                .iter()
                .map(|p| {
                    let line = esc(&p.line);
                    format!(r#"<figure class="s-frame"><img src="/p/{}/pic/{}.png" alt="{line}" loading="lazy" width="240" height="135"><figcaption>{line}</figcaption></figure>"#, m.slug, p.id)
                })
                .collect();
            ("My photos", format!(r#"<div class="s-gallery">{shots}</div><a href="/p/{}/show">Watch them all</a>"#, m.slug))
        }
        "film" => ("My movie", film(d.muse, m.name)),
        "music" => (
            "My song",
            format!(
                r#"<form class="s-song" data-tune-form><input type="hidden" name="tune" value="{}"><button class="btn btn-secondary icon-btn" type="button" data-test title="Hear it" aria-label="Hear it">♪</button><span class="s-bars" aria-hidden="true"><i></i><i></i><i></i><i></i><i></i></span></form>"#,
                song(d.muse)
            ),
        ),
        "likes" => {
            let mut likes = vec![("I love", lean.to_string()), ("My colour", THEMES[d.theme].1.to_string())];
            if let Some(place) = m.place {
                likes.push(("I go to", esc(place)));
            }
            let rows: String = likes.iter().map(|(k, v)| format!("<dt>{k}</dt><dd>{v}</dd>")).collect();
            ("Things I like", format!("<dl>{rows}</dl>"))
        }
        "diary" if !m.diary.is_empty() => {
            let rows: String = m.diary.iter().map(|(date, n)| format!("<li><time>{date}</time> {}</li>", esc(&n.line))).collect();
            ("My diary", format!("<ul>{rows}</ul>"))
        }
        _ => return String::new(),
    };
    format!(r#"<section class="s-box" data-part="{part}"><h3>{title}</h3>{inner}</section>"#)
}

fn render(d: &Design, m: &Material, motto: &str, lean: &str, hits: u64) -> String {
    let [one, two] = d.stickers.map(sticker);
    let many = (one.clone() + &two).repeat(1 + m.level.min(3));
    let hero = format!(
        r#"<header class="s-hero"><span class="s-tag">★ Made by {name} on his PC ★</span><h2>{greeting}</h2><div class="s-ticker"><span>{one} {motto} {two}</span></div></header>"#,
        name = esc(m.name),
        greeting = GREETINGS[d.greeting].replace("{}", &esc(m.name)),
        motto = esc(motto),
    );
    // The sidebar keeps the small things beside the big ones.
    let small = |p: &&&str| LAYOUTS[d.layout] == "sidebar" && ["about", "likes", "music"].contains(*p);
    let boxes = |list: Vec<&&'static str>| list.into_iter().map(|p| section(d, p, m, lean)).collect::<String>();
    let middle = if LAYOUTS[d.layout] == "sidebar" {
        format!(
            r#"<div class="s-side">{}</div><div class="s-main">{}</div>"#,
            boxes(d.parts.iter().filter(small).collect()),
            boxes(d.parts.iter().filter(|p| !small(p)).collect())
        )
    } else {
        boxes(d.parts.iter().collect())
    };
    format!(
        r#"<div class="site" data-site-layout="{}" data-site-theme="{}" data-site-pattern="{}" data-site-frame="{}">{hero}{middle}
<footer class="s-foot"><div class="s-deco">{many}</div><span class="s-tag">Visitor #{hits:06}</span><a class="btn btn-primary" href="/p/{}/life">← Back to Life</a></footer></div>
<script>{}{}</script>"#,
        LAYOUTS[d.layout],
        THEMES[d.theme].0,
        PATTERNS[d.pattern],
        FRAMES[d.frame],
        m.slug,
        include_str!("tune.js"),
        include_str!("site.js"),
    )
}

pub async fn page(State(app): State<App>, Path(slug): Path<String>) -> Response {
    let Some(h) = shown(&app, &slug) else { return missing() };
    let out = (|| -> Res<Html<String>> {
        let home = app.home(h.id)?;
        let (pets, pictures, name) = gathered(&home, &h.slug)?;
        let pet = pets.first();
        let bio = crate::life::summary(&home)?.unwrap_or_else(|| format!("Hi! I am {name}. I made this website on my PC between adventures!"));
        let hits: u64 = home.get("site_hits")?.and_then(|s| s.parse().ok()).unwrap_or(0) + 1;
        let _ = home.set("site_hits", Some(&hits.to_string()));

        let seed = crate::look::seed_of(&h.slug, pet);
        let level = pet.map_or(0, |p| crate::look::level(&p.stage));
        // What he likes is settled once for each stage, so the page holds still between visits.
        let who = format!("{level}:{seed}");
        let kept = home.get("site.pet")?.and_then(|k| k.strip_prefix(&format!("{who}|")).and_then(|t| t.parse().ok()));
        let taste = match kept {
            Some(taste) => taste,
            None => {
                let taste = crate::look::taste(&home, seed)?;
                home.set("site.pet", Some(&format!("{who}|{taste}")))?;
                taste
            }
        };
        let take = home.get("site.take")?.and_then(|s| s.parse().ok()).unwrap_or(0);
        let design = compose(seed, taste, level, take);

        let gen = pet.map_or(0, |p| p.gen);
        let news = home.history("", 300)?;
        let mine = || news.iter().filter(|n| n.gen == gen);
        let diary = mine()
            .filter(|n| !n.line.is_empty())
            .take(5)
            .map(|n| (app.local(n.at).format("%Y-%m-%d").to_string(), n))
            .collect();
        let mut places = std::collections::HashMap::new();
        mine().filter(|n| !n.place.is_empty()).for_each(|n| *places.entry(n.place.as_str()).or_insert(0) += 1);
        let m = Material {
            name: &name,
            slug: &h.slug,
            bio: &bio,
            level,
            pictures: pictures.iter().filter(|p| p.gen == gen).take(6).collect(),
            diary,
            place: places.into_iter().max_by_key(|&(p, n)| (n, p)).map(|(p, _)| p),
        };
        let motto = crate::look::of(&app, &h).motto;
        let motto = if motto.is_empty() { "Hello, visitor!" } else { &motto };
        let body = render(&design, &m, motto, LEANS[taste % LEANS.len()].3, hits);
        Ok(pet_page(&app, &h, pet, &format!("{name}'s Site"), &pictures, &body))
    })();
    answer(&h, out)
}

/// The owner asks him to put the page together afresh.
pub async fn redo(_: Admin, State(app): State<App>, Path(slug): Path<String>) -> Response {
    let Some(h) = shown(&app, &slug) else { return missing() };
    let done = app.home(h.id).and_then(|home| {
        let take: u64 = home.get("site.take")?.and_then(|s| s.parse().ok()).unwrap_or(0) + 1;
        home.set("site.take", Some(&take.to_string()))
    });
    match done {
        Ok(()) => Redirect::to(&format!("/p/{}/site", h.slug)).into_response(),
        Err(e) => answer(&h, Err(e)),
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::collections::HashSet;

    #[test]
    fn hardly_any_two_are_alike_and_each_stays_itself() {
        let all: Vec<Design> = (1..=300).map(|s| compose(s, (s % 5) as usize, 3, 0)).collect();
        assert_eq!(all.iter().map(|d| d.layout).collect::<HashSet<_>>().len(), LAYOUTS.len());
        assert_eq!(all.iter().map(|d| d.theme).collect::<HashSet<_>>().len(), THEMES.len());
        assert_eq!(all.iter().collect::<HashSet<_>>().len(), 300);
        assert_eq!(compose(7, 2, 3, 0), compose(7, 2, 3, 0));
        assert_ne!(compose(7, 2, 3, 0), compose(7, 2, 3, 1));
    }

    #[test]
    fn what_he_likes_shows() {
        for (taste, lean) in LEANS.iter().enumerate() {
            let liked = (1..=200).filter(|&s| lean.0.contains(&compose(s, taste, 3, 0).layout)).count();
            assert!(liked > 150, "{taste}: {liked}");
            assert_eq!(compose(1, taste, 3, 0).stickers[0], lean.2);
        }
    }

    #[test]
    fn every_song_plays() {
        for muse in 1..200 {
            assert!(crate::tune::clean(&song(muse)).is_some(), "{}", song(muse));
        }
    }
}
