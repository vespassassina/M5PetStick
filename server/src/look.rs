//! Each pet's own blog: a set of colours, a pixel banner and a line in his words.
//!
//! A baby wears the Hub's colours. From then on he chooses his own each time he
//! grows up a stage, from his seed and what he likes doing. The owner can choose
//! for him, or hand the choice back.

use crate::app::{App, HomeRow};
use crate::html::esc;
use crate::store::{Home, Res, Pet};

const STAGES: [&str; 6] = ["baby", "toddler", "pupil", "teen", "grown", "elder"];

/// accent, hover, subtle, border, text, on-accent, plate, sky, page, surface
type Colours = [&'static str; 10];
const NAMES: [&str; 10] =
    ["accent", "accent-hover", "accent-subtle", "accent-border", "accent-text", "accent-fg", "plate", "sky", "bg", "surface"];

/// key, name, day, night
const LOOKS: [(&str, &str, Colours, Colours); 6] = [
    (
        "classic",
        "Classic",
        ["#e06a3b", "#cc5a2d", "#fff0e6", "#f5b493", "#a3431e", "#ffffff", "#222b4f", "#7ec8f2", "#f6f3ea", "#fffdf8"],
        ["#f08354", "#ff9466", "#2e1f2b", "#7a4232", "#ffb491", "#11162b", "#283360", "#4a8fd6", "#11162b", "#1a213d"],
    ),
    (
        "sea",
        "Sea",
        ["#14707f", "#105d6a", "#dcf0f3", "#9fd0d8", "#0f5a66", "#ffffff", "#17414f", "#8fd3e0", "#eef5f4", "#fbfefd"],
        ["#5fc3d3", "#7ad0dd", "#15333c", "#2b5a66", "#9adde8", "#0d1c22", "#1d3b47", "#2f6c7d", "#0d1c22", "#14272f"],
    ),
    (
        "meadow",
        "Meadow",
        ["#3d7a34", "#32652a", "#e3f1df", "#b4d6ac", "#2f6128", "#ffffff", "#28452b", "#a8dcef", "#f2f5ea", "#fdfef9"],
        ["#8fcb7f", "#a3d895", "#213620", "#3f5f39", "#b7e2ab", "#121c12", "#2a3f28", "#3c6a76", "#121c12", "#1b281a"],
    ),
    (
        "ember",
        "Ember",
        ["#b23b2e", "#972f24", "#fbe4e0", "#eeb3aa", "#912c22", "#ffffff", "#4a2027", "#f6b48a", "#f8f0ec", "#fffbf9"],
        ["#f2877a", "#f69d92", "#40201f", "#7a3b36", "#f8b4ab", "#221214", "#4a262c", "#7d4433", "#221214", "#2e1a1d"],
    ),
    (
        "plum",
        "Plum",
        ["#7a4a9e", "#663c85", "#eee4f6", "#cfb5e2", "#623a82", "#ffffff", "#3a2752", "#b9b4ee", "#f4f0f6", "#fdfbff"],
        ["#c39ae4", "#d0afeb", "#322348", "#5e4581", "#dbc0f2", "#19122a", "#39285a", "#4c4490", "#19122a", "#231a38"],
    ),
    (
        "night",
        "Night",
        ["#4257b2", "#37489a", "#e3e7f7", "#b3bce6", "#33448f", "#ffffff", "#161c3d", "#7f8fd0", "#eef0f6", "#fcfcff"],
        ["#93a5f5", "#aab8f8", "#1c2346", "#3a4784", "#bfcaff", "#0b0e1f", "#202857", "#2c3a78", "#0b0e1f", "#12162c"],
    ),
];

/// What he likes doing, the two looks that go with it, the motif on his banner, and what he says.
const TASTES: [(&str, [&str; 2], &str, [&str; 3]); 5] = [
    ("petted", ["plum", "ember"], "heart", ["Scratch behind the ears, please.", "Soft things only.", "One more cuddle."]),
    ("fed", ["ember", "meadow"], "fruit", ["Is it lunch yet?", "I never met a snack I did not like.", "Crumbs are treasure."]),
    ("played", ["meadow", "sea"], "ball", ["Throw it again!", "Five more minutes.", "I let you win."]),
    ("place", ["sea", "night"], "peak", ["Somewhere new today.", "I have seen the other side of the hill.", "Maps are for reading twice."]),
    ("friend", ["night", "plum"], "pair", ["Two is better.", "Visitors welcome.", "Saving you a seat."]),
];

pub struct Look {
    pub key: &'static str,
    pub banner: String,
    pub motto: String,
}

impl Look {
    fn plain() -> Look {
        Look { key: "classic", banner: String::new(), motto: String::new() }
    }

    /// The banner and motto that top his pages.
    pub fn head(&self) -> String {
        if self.motto.is_empty() {
            return String::new();
        }
        format!(r#"<div class="blog-head">{}<p class="motto">{}</p></div>"#, self.banner, esc(&self.motto))
    }
}

fn known(key: &str) -> Option<&'static str> {
    LOOKS.iter().find(|l| l.0 == key).map(|l| l.0)
}

pub fn of(app: &App, h: &HomeRow) -> Look {
    app.home(h.id).and_then(|home| read(&home, h)).unwrap_or_else(|_| Look::plain())
}

fn read(home: &Home, h: &HomeRow) -> Res<Look> {
    let mut look = grown(home, h)?.unwrap_or_else(Look::plain);
    if let Some(key) = home.get("look")?.as_deref().and_then(known) {
        look.key = key;
    }
    Ok(look)
}

/// His own choice, made once per stage and kept until the next.
fn grown(home: &Home, h: &HomeRow) -> Res<Option<Look>> {
    let Some(pet) = home.pet()? else { return Ok(None) };
    let stage = pet.stage.to_ascii_lowercase();
    let Some(level) = STAGES.iter().position(|s| *s == stage).filter(|l| *l > 0) else { return Ok(None) };
    let seed = seed_of(&h.slug, Some(&pet));
    let who = format!("{stage}:{seed}");
    let kept = home.get("look.pet")?.unwrap_or_default();
    let mut parts = kept.splitn(4, '|');
    if let (Some(w), Some(key), Some(motif), Some(motto)) = (parts.next(), parts.next(), parts.next(), parts.next()) {
        if let (true, Some(key)) = (w == who, known(key)) {
            return Ok(Some(Look { key, banner: banner(seed, level, motif), motto: motto.into() }));
        }
    }
    let taste = &TASTES[taste(home, seed)?];
    let turn = seed as usize / 5 + level;
    let (key, motif, motto) = (taste.1[turn % 2], taste.2, taste.3[turn % 3]);
    home.set("look.pet", Some(&format!("{who}|{key}|{motif}|{motto}")))?;
    Ok(Some(Look { key: known(key).unwrap_or("classic"), banner: banner(seed, level, motif), motto: motto.into() }))
}

/// His own number: what the stick calls him, or else his home's name.
pub(crate) fn seed_of(slug: &str, pet: Option<&Pet>) -> u64 {
    pet.and_then(|p| p.state["id"].as_u64()).filter(|n| *n != 0).unwrap_or_else(|| {
        slug.bytes().fold(7u64, |a, b| a.wrapping_mul(31).wrapping_add(b.into()))
    })
}

/// How far he has grown, from 0 for a baby.
pub(crate) fn level(stage: &str) -> usize {
    STAGES.iter().position(|s| s.eq_ignore_ascii_case(stage)).unwrap_or(0)
}

/// Which of the tastes is his: what he does most, or with no history yet, what his seed says.
pub(crate) fn taste(home: &Home, seed: u64) -> Res<usize> {
    let history = home.history("", 300)?;
    let favourite = TASTES
        .iter()
        .enumerate()
        .map(|(i, t)| (history.iter().filter(|n| n.what == t.0).count(), i))
        .filter(|(n, _)| *n > 0)
        .max_by_key(|(n, _)| *n);
    Ok(favourite.map_or((seed % TASTES.len() as u64) as usize, |f| f.1))
}

/// A strip of pixels: sky, his own hills, and what he likes lying about. More of it as he grows.
fn banner(seed: u64, level: usize, motif: &str) -> String {
    let mut n = seed.wrapping_mul(0x9E37_79B9_7F4A_7C15) | 1;
    let mut roll = move |most: u64| {
        n ^= n << 13;
        n ^= n >> 7;
        n ^= n << 17;
        n % most
    };
    let mut out = String::from(
        r#"<svg class="banner" viewBox="0 0 128 16" preserveAspectRatio="xMidYMax slice" shape-rendering="crispEdges" aria-hidden="true">"#,
    );
    let rect = |x: u64, y: u64, w: u64, h: u64, fill: &str| format!(r#"<rect x="{x}" y="{y}" width="{w}" height="{h}" style="fill:{fill}"/>"#);
    out += &rect(0, 0, 128, 16, "var(--sky)");
    let sun = 88 + roll(28);
    out += &rect(sun + 1, 2, 2, 4, "var(--gold)");
    out += &rect(sun, 3, 4, 2, "var(--gold)");
    for i in 0..3 {
        let (x, y) = (i * 40 + roll(22) + 2, 2 + roll(3));
        out += &rect(x + 2, y, 4, 1, "var(--polaroid)");
        out += &rect(x, y + 1, 9, 1, "var(--polaroid)");
    }
    // Far hills: one step up or down at a time, so they roll.
    let mut height = 4 + roll(3);
    for i in 0..32 {
        height = (height + roll(3)).saturating_sub(1).clamp(4, 7);
        out += &rect(i * 4, 16 - height, 4, height, "color-mix(in srgb,var(--meadow) 55%,var(--sky))");
    }
    out += &rect(0, 12, 128, 4, "var(--meadow)");
    // What he likes, standing on the grass. One more for every stage he grew.
    let (ink, red, gold, leaf) = ("color-mix(in srgb,var(--plate) 50%,var(--gold))", "var(--accent)", "var(--gold)", "color-mix(in srgb,var(--meadow) 60%,var(--plate))");
    let shape: &[(u64, u64, u64, u64, &str)] = match motif {
        "heart" => &[(1, 2, 2, 1, red), (4, 2, 2, 1, red), (0, 3, 7, 2, red), (1, 5, 5, 1, red), (2, 6, 3, 1, red), (3, 7, 1, 1, red)],
        "fruit" => &[(3, 4, 1, 4, ink), (1, 0, 5, 5, leaf), (0, 1, 7, 3, leaf), (2, 1, 1, 1, gold), (4, 3, 1, 1, gold), (1, 3, 1, 1, gold)],
        "ball" => &[(2, 3, 3, 5, gold), (1, 4, 5, 3, gold), (3, 3, 1, 5, "var(--polaroid)")],
        "peak" => &[(3, 2, 1, 1, "var(--polaroid)"), (2, 3, 3, 1, "var(--polaroid)"), (2, 4, 3, 1, ink), (1, 5, 5, 1, ink), (0, 6, 7, 2, ink)],
        _ => &[(1, 2, 1, 6, ink), (2, 2, 4, 3, gold), (4, 3, 2, 3, gold)],
    };
    let many = level as u64 + 1;
    for i in 0..many {
        let x = i * 128 / many + 4 + roll(128 / many - 11);
        for (dx, dy, w, h, fill) in shape {
            out += &rect(x + dx, 6 + dy, *w, *h, fill);
        }
    }
    out + "</svg>"
}

/// The rules behind `data-look`, appended to the style sheet.
pub fn css() -> String {
    let vars = |key: &str, c: &Colours| {
        let mut out: String = NAMES.iter().zip(c).map(|(n, v)| format!("--{n}:{v};")).collect();
        // Classic's greys are the Hub's own; the others tint theirs to match.
        if key != "classic" {
            out += "--surface-hover:color-mix(in srgb,var(--surface),var(--plate) 7%);\
                    --border-subtle:color-mix(in srgb,var(--surface),var(--accent) 16%);\
                    --border:color-mix(in srgb,var(--surface),var(--accent) 30%);\
                    --bar-bg:color-mix(in srgb,var(--bg) 88%,transparent);";
        }
        out
    };
    let mut out = String::new();
    for (key, _, day, night) in &LOOKS {
        let (day, night) = (vars(key, day), vars(key, night));
        out += &format!("[data-look={key}]{{{day}}}\n");
        out += &format!("@media (prefers-color-scheme: dark){{:root:not([data-theme=\"light\"]) [data-look={key}]{{{night}}}}}\n");
        out += &format!(":root[data-theme=\"dark\"] [data-look={key}]{{{night}}}\n");
    }
    out
}

/// The owner's choice: one of the looks, or his own.
pub fn picker(app: &App, h: &HomeRow) -> String {
    let chosen = app.home(h.id).and_then(|home| home.get("look")).ok().flatten().unwrap_or_default();
    let button = |key: &str, look: &str, name: &str| {
        format!(
            r#"<button class="btn btn-secondary look" name="look" value="{key}" data-look="{look}" aria-pressed="{}"><span class="swatch"></span>{name}</button>"#,
            key == chosen
        )
    };
    let mut buttons = button("", of(app, h).key, "His choice");
    for (key, name, _, _) in &LOOKS {
        buttons += &button(key, key, name);
    }
    format!(r#"<form method="post" action="/h/{}/look" class="row">{buttons}</form>"#, h.slug)
}

/// Keeps the owner's choice; anything unknown hands it back to the pet.
pub fn set(home: &Home, key: &str) -> Res<()> {
    home.set("look", known(key))
}
