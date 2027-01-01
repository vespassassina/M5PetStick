//! Sprint 15: the maker — ask for a toy, clothes, or furniture, see 3 pixel-art tries
//! on a day/night island, tweak any pixel in the editor, and Give it to the stick (SV9).
//! Works with AI (when Brain is enabled & within daily limit) and without AI (procedural + editor).

use crate::app::{App, HomeRow, Push};
use crate::html::esc;
use crate::store::{now, Res};
use crate::system::{alert, button, choice, field, hidden, home_page, missing, Admin};
use axum::extract::{Form, Path, State};
use axum::response::{IntoResponse, Response};
use serde::{Deserialize, Serialize};
use serde_json::json;
use std::collections::HashMap;

pub const MAX_THINGS: usize = 32;
pub const MAX_PLACES: usize = 8;

/// Sprint 20: AI/custom place (fly or sail) backed by a 32-bit cave seed + RGB565 theme.
#[derive(Clone, Serialize, Deserialize)]
#[serde(default)]
pub struct CustomPlace {
    pub id: u64,
    pub name: String,
    pub by: String, // "plane" | "boat"
    pub seed: u32,
    pub wall: u16,
    pub floor: u16,
    pub accent: u16,
    pub at: i64,
}

impl Default for CustomPlace {
    fn default() -> Self {
        Self { id: 0, name: String::new(), by: "plane".into(), seed: 1, wall: 0x3A28, floor: 0x1924, accent: 0x4E88, at: 0 }
    }
}

impl CustomPlace {
    pub fn to_wire(&self) -> String {
        json!({
            "type": "place",
            "seed": self.seed,
            "wall": self.wall,
            "floor": self.floor,
            "acc": self.accent,
            "by": if self.by == "boat" { 1 } else { 0 },
            "name": self.name,
        })
        .to_string()
    }
}

pub fn generate_places(prompt: &str) -> Vec<CustomPlace> {
    let clean: String = prompt.chars().filter(|c| !c.is_control()).collect::<String>().trim().chars().take(20).collect();
    let base = if clean.is_empty() { "Mystery Island".into() } else { clean };
    let low = base.to_lowercase();
    let by = if low.contains("island") || low.contains("sea") || low.contains("reef") || low.contains("boat") { "boat" } else { "plane" };
    let mut hash: u32 = 2166136261;
    for b in base.bytes() {
        hash = (hash ^ b as u32).wrapping_mul(16777619);
    }
    let themes: [(u16, u16, u16); 3] = if low.contains("volcan") || low.contains("fire") || low.contains("lava") {
        [(0x6100, 0x3080, 0xFD20), (0x7800, 0x4000, 0xFFE0), (0x5186, 0x20C2, 0xF800)]
    } else if low.contains("ice") || low.contains("snow") || low.contains("crystal") {
        [(0x3DDF, 0x1950, 0xFFFF), (0x2990, 0x10C8, 0x7FFF), (0x4B7F, 0x2190, 0xC618)]
    } else {
        [(0x3A28, 0x1924, 0x4E88), (0x6246, 0x3164, 0xFD20), (0x2990, 0x10C8, 0x3DDF)]
    };
    (0..3)
        .map(|i| CustomPlace {
            id: i as u64 + 1,
            name: format!("{base} #{}", i + 1),
            by: by.into(),
            seed: (hash.wrapping_add(i as u32 * 997)).max(1),
            wall: themes[i].0,
            floor: themes[i].1,
            accent: themes[i].2,
            at: now(),
        })
        .collect()
}

pub fn list_places(app: &App, home_id: i64) -> Res<Vec<CustomPlace>> {
    let home = app.home(home_id)?;
    Ok(home.get("made_places")?.and_then(|s| serde_json::from_str(&s).ok()).unwrap_or_default())
}

pub fn give_place(app: &App, home_id: i64, mut place: CustomPlace) -> Res<CustomPlace> {
    let mut items = list_places(app, home_id)?;
    place.seed = place.seed.max(1);
    place.at = now();
    place.id = items.iter().map(|p| p.id).max().unwrap_or(0) + 1;
    if items.len() >= MAX_PLACES {
        items.remove(0);
    }
    items.push(place.clone());
    app.home(home_id)?.set("made_places", Some(&serde_json::to_string(&items)?))?;
    app.push(home_id, Push::Send(place.to_wire()));
    Ok(place)
}

/// 7-colour RGB565 palette (0 = transparent). Matches the stick's bright pixel art.
pub const DEFAULT_PAL: [u16; 8] = [0x0000, 0xF800, 0xFFE0, 0x3E80, 0x3DDF, 0xFFFF, 0x82A4, 0x18E3];
const PAL_HEX: [&str; 8] = ["transparent", "#ff3b30", "#ffd447", "#4fae4a", "#3a9bd9", "#ffffff", "#8f5932", "#1c2238"];

#[derive(Clone, Serialize, Deserialize)]
#[serde(default)]
pub struct Thing {
    pub id: u64,
    pub name: String,
    pub kind: String, // "clothes" | "toy" | "furniture"
    pub w: usize,
    pub h: usize,
    pub pal: [u16; 8],
    pub rows: Vec<String>, // h strings of w chars '0'..'7'
    pub given: bool,
    pub at: i64,
}

impl Default for Thing {
    fn default() -> Self {
        Self {
            id: 0,
            name: String::new(),
            kind: "clothes".into(),
            w: 16,
            h: 12,
            pal: DEFAULT_PAL,
            rows: vec!["0".repeat(16); 12],
            given: false,
            at: 0,
        }
    }
}

impl Thing {
    pub fn kind_id(&self) -> u8 {
        match self.kind.as_str() {
            "clothes" => 1,
            "toy" => 2,
            "furniture" => 3,
            _ => 1,
        }
    }

    /// Compact wire JSON for the stick (`HubMsg::Made`).
    pub fn to_wire(&self) -> String {
        let px: String = self.rows.iter().flat_map(|r| r.chars()).collect();
        json!({
            "type": "made",
            "k": self.kind_id(),
            "w": self.w,
            "h": self.h,
            "px": px,
        })
        .to_string()
    }
}

/// Sanitize user/AI pixel rows to exact w x h of '0'..'7'.
pub fn clean_rows(raw: &[String], w: usize, h: usize) -> Vec<String> {
    let mut out = Vec::with_capacity(h);
    for y in 0..h {
        let src = raw.get(y).map(String::as_str).unwrap_or("");
        let mut row: String = src.chars().filter(|c| ('0'..='7').contains(c)).take(w).collect();
        while row.len() < w {
            row.push('0');
        }
        out.push(row);
    }
    out
}

/// Deterministic offline 3-try pixel-art generator so Maker works with zero AI cost.
pub fn generate_tries(prompt: &str, kind: &str) -> Vec<Thing> {
    let (w, h) = match kind {
        "toy" => (16, 16),
        "furniture" => (20, 16),
        _ => (16, 12), // clothes (hat)
    };
    let low = prompt.to_lowercase();
    let main_c = if low.contains("red") {
        '1'
    } else if low.contains("yellow") || low.contains("gold") {
        '2'
    } else if low.contains("green") {
        '3'
    } else if low.contains("blue") {
        '4'
    } else if low.contains("white") {
        '5'
    } else if low.contains("brown") {
        '6'
    } else {
        '1'
    };
    let trim_c = if main_c == '2' { '1' } else { '2' };
    let clean_name: String = prompt.chars().filter(|c| !c.is_control()).collect::<String>().trim().chars().take(24).collect();
    let base_name = if clean_name.is_empty() { "Custom thing".into() } else { clean_name };

    (0..3)
        .map(|variant| {
            let mut rows = vec![vec!['0'; w]; h];
            if kind == "clothes" {
                // Three hat silhouettes: rounded beanie, pointed wizard/party, wide-brim hat
                for y in 2..h - 1 {
                    let span = match variant {
                        0 => ((y - 1) * 2).min(w - 4),
                        1 => (y).min(w - 4),
                        _ => if y >= h - 3 { w - 2 } else { (w - 6).min(y * 2) },
                    };
                    let x0 = (w - span) / 2;
                    for x in x0..x0 + span {
                        rows[y][x] = if y == h - 2 || (variant == 1 && y == 3) { trim_c } else { main_c };
                    }
                }
            } else if kind == "toy" {
                // Three toy silhouettes: kite, star, ball
                let cx = w as i32 / 2;
                let cy = h as i32 / 2;
                for y in 1..h - 1 {
                    for x in 1..w - 1 {
                        let dx = (x as i32 - cx).abs();
                        let dy = (y as i32 - cy).abs();
                        let hit = match variant {
                            0 => dx + dy <= 5,
                            1 => dx + dy <= 6 && (dx <= 2 || dy <= 2),
                            _ => dx * dx + dy * dy <= 25,
                        };
                        if hit {
                            rows[y][x] = if (x + y) % 4 == 0 { trim_c } else { main_c };
                        }
                    }
                }
            } else {
                // Furniture: table/lamp/chair
                for y in 3..h - 1 {
                    for x in 2..w - 2 {
                        let hit = match variant {
                            0 => y <= 5 || x == 3 || x == w - 4,
                            1 => (y <= 6 && x >= 5 && x < w - 5) || (x >= w / 2 - 1 && x <= w / 2),
                            _ => y >= h - 5 || x <= 4 || x >= w - 5,
                        };
                        if hit {
                            rows[y][x] = if y == 4 || y == h - 4 { trim_c } else { main_c };
                        }
                    }
                }
            }
            Thing {
                id: variant as u64 + 1,
                name: format!("{base_name} #{}", variant + 1),
                kind: kind.into(),
                w,
                h,
                pal: DEFAULT_PAL,
                rows: rows.into_iter().map(|r| r.into_iter().collect()).collect(),
                given: false,
                at: now(),
            }
        })
        .collect()
}

/// The AI's pixels for a thing, cleaned. None when the answer is not a drawing.
fn drawn(raw: &str) -> Option<Thing> {
    let v: serde_json::Value = serde_json::from_str(raw.get(raw.find('{')?..=raw.rfind('}')?)?).ok()?;
    let kind = v["kind"].as_str()?;
    let (w, h) = match kind {
        "clothes" => (16, 12),
        "toy" => (16, 16),
        "furniture" => (20, 16),
        _ => return None,
    };
    let rows: Vec<String> = v["rows"].as_array()?.iter().filter_map(|r| r.as_str().map(String::from)).collect();
    let rows = clean_rows(&rows, w, h);
    let inked = rows.iter().flat_map(|r| r.chars()).filter(|c| *c != '0').count();
    (inked >= 8).then(|| Thing { kind: kind.into(), w, h, rows, ..Default::default() })
}

/// Without the AI: only the few shapes the offline generator really has.
fn simple(what: &str) -> Option<Thing> {
    let noun = what.split(" with ").next()?.split(' ').last()?;
    let (kind, shape) = match noun {
        "cap" | "beanie" => ("clothes", 0),
        "crown" => ("clothes", 1),
        "hat" => ("clothes", 2),
        "kite" => ("toy", 0),
        "star" => ("toy", 1),
        "ball" | "toy" => ("toy", 2),
        "table" => ("furniture", 0),
        "lamp" => ("furniture", 1),
        "chair" => ("furniture", 2),
        _ => return None,
    };
    generate_tries(what, kind).into_iter().nth(shape)
}

/// Draws what was asked for and gives it to him. Says who drew it; None when nobody could.
pub(crate) async fn make(app: &App, home_id: i64, what: &str) -> Res<Option<&'static str>> {
    let prompt = format!(
        "Draw pixel art for a small virtual pet: {}. Pick kind: clothes (worn on the head, 16 wide, 12 high), \
         toy (16x16) or furniture (20x16). Colours: 0 see-through, 1 red, 2 yellow, 3 green, 4 blue, 5 white, \
         6 brown, 7 dark. Reply ONLY JSON: {{\"kind\":\"...\",\"rows\":[\"one string of colour digits per row\"]}}",
        json!(what),
    );
    let ai = match crate::director::ask_text_within(app, home_id, &prompt, 700, 2000, 30).await {
        Ok(raw) => raw.and_then(|r| drawn(&r)),
        Err(e) => {
            eprintln!("home {home_id}: drawing: {e}");
            None
        }
    };
    let (thing, by) = match (ai, simple(what)) {
        (Some(t), _) => (t, "made by AI"),
        (None, Some(t)) => (t, "made, simple shape"),
        (None, None) => return Ok(None),
    };
    give(app, home_id, Thing { name: what.into(), ..thing })?;
    Ok(Some(by))
}

pub fn list(app: &App, home_id: i64) -> Res<Vec<Thing>> {
    let home = app.home(home_id)?;
    Ok(home.get("made_things")?.and_then(|s| serde_json::from_str(&s).ok()).unwrap_or_default())
}

pub fn save_list(app: &App, home_id: i64, items: &[Thing]) -> Res<()> {
    app.home(home_id)?.set("made_things", Some(&serde_json::to_string(items)?))
}

/// Save a thing to this pet's shelf (max 32) and push it to the stick right away (SV9).
pub fn give(app: &App, home_id: i64, mut thing: Thing) -> Res<Thing> {
    let mut items = list(app, home_id)?;
    thing.w = thing.w.clamp(4, 24);
    thing.h = thing.h.clamp(4, 24);
    thing.rows = clean_rows(&thing.rows, thing.w, thing.h);
    thing.given = true;
    thing.at = now();
    let next = items.iter().map(|t| t.id).max().unwrap_or(0) + 1;
    thing.id = next;
    if items.len() >= MAX_THINGS {
        items.remove(0);
    }
    items.push(thing.clone());
    save_list(app, home_id, &items)?;
    app.home(home_id)?.set("made_pending", Some(&thing.to_wire()))?;
    app.push(home_id, Push::Send(thing.to_wire()));
    Ok(thing)
}

fn preview_svg(t: &Thing, night: bool) -> String {
    let sky = if night { "#141a3a" } else { "#7ec8f2" };
    let grass = if night { "#2a5238" } else { "#4fae4a" };
    let mut rects = String::new();
    for (y, row) in t.rows.iter().enumerate() {
        for (x, ch) in row.chars().enumerate() {
            let idx = (ch as usize).saturating_sub(b'0' as usize);
            if idx > 0 && idx < PAL_HEX.len() {
                rects.push_str(&format!(r#"<rect x="{}" y="{}" width="1" height="1" fill="{}"/>"#, x + 4, y + 2, PAL_HEX[idx]));
            }
        }
    }
    format!(
        r#"<svg viewBox="0 0 {} {}" style="width:96px;height:72px;border-radius:8px;image-rendering:pixelated" shape-rendering="crispEdges"><rect width="100%" height="100%" fill="{sky}"/><rect y="{}" width="100%" height="6" fill="{grass}"/>{rects}</svg>"#,
        t.w + 8,
        t.h + 8,
        t.h + 2
    )
}

pub(crate) fn tab_html(app: &App, h: &HomeRow) -> Res<String> {
    let base = format!("/h/{}/maker", h.slug);
    let items = list(app, h.id)?;
    let places = list_places(app, h.id)?;
    let tries: Vec<Thing> = app.home(h.id)?.get("maker_tries")?.and_then(|s| serde_json::from_str(&s).ok()).unwrap_or_default();
    let place_tries: Vec<CustomPlace> = app.home(h.id)?.get("maker_place_tries")?.and_then(|s| serde_json::from_str(&s).ok()).unwrap_or_default();

    let mut tries_html = String::new();
    for t in &tries {
        let px_text = t.rows.join("\n");
        tries_html.push_str(&format!(
            r#"<form method="post" action="{base}" class="card form">{}{}<div class="row">{}{}</div>{}{}{}{}</form>"#,
            hidden("do", "give"),
            hidden("kind", &t.kind),
            preview_svg(t, false),
            preview_svg(t, true),
            hidden("w", &t.w.to_string()),
            hidden("h", &t.h.to_string()),
            field("Name", "name", "text", &format!(r#"required maxlength="24" value="{}""#, esc(&t.name))),
            format!(
                r#"<label class="field"><span class="label">Pixels (0 transparent, 1-7 colours)</span><textarea class="input" name="rows" rows="6" style="font-family:var(--font-mono)">{}</textarea></label>{}"#,
                esc(&px_text),
                button("Give to him", "primary")
            ),
        ));
    }

    for p in &place_tries {
        tries_html.push_str(&format!(
            r#"<form method="post" action="{base}" class="card form">{}{}{}{}{}{}{}{}</form>"#,
            hidden("do", "give_place"),
            hidden("by", &p.by),
            hidden("seed", &p.seed.to_string()),
            hidden("wall", &p.wall.to_string()),
            hidden("floor", &p.floor.to_string()),
            hidden("acc", &p.accent.to_string()),
            field("Place name", "name", "text", &format!(r#"required maxlength="24" value="{}""#, esc(&p.name))),
            button(&format!("Send him by {}", esc(&p.by)), "primary"),
        ));
    }

    let mut shelf_html = String::new();
    for t in items.iter().rev() {
        shelf_html.push_str(&format!(
            r#"<div class="card"><div class="row">{}<div><b>{}</b><br><small>{}</small></div></div></div>"#,
            preview_svg(t, false),
            esc(&t.name),
            esc(&t.kind),
        ));
    }
    let mut places_html = String::new();
    for p in places.iter().rev() {
        places_html.push_str(&format!(
            r#"<div class="card"><b>{}</b><br><small>by {} · seed #{}</small></div>"#,
            esc(&p.name),
            esc(&p.by),
            p.seed,
        ));
    }

    Ok(format!(
        r#"<form method="post" action="{base}" class="form card"><h3>Ask the Maker</h3><small>Free of shells. Works offline or with Brain.</small>{}{}{}{}</form>
<div class="cards">{tries_html}</div>
<h3>His shelf ({}/{MAX_THINGS})</h3><div class="cards">{shelf_html}</div>
<h3>His places ({}/{MAX_PLACES})</h3><div class="cards">{places_html}</div>"#,
        hidden("do", "ask"),
        field("What should we make?", "prompt", "text", r#"required placeholder="a red pirate hat or crystal cave""#),
        choice("Kind", "kind", 0, &[(0, "Clothes (hat)"), (1, "Toy"), (2, "Furniture"), (3, "Place (fly/sail)"), (4, "Surprise / Activity")]),
        button("Make 3 tries", "primary"),
        items.len(),
        places.len(),
    ))
}

pub async fn act(_: Admin, State(app): State<App>, Path(slug): Path<String>, Form(f): Form<HashMap<String, String>>) -> Response {
    let Some(h) = app.by_slug(&slug) else { return missing() };
    let get = |k: &str| f.get(k).map(String::as_str).unwrap_or("");
    let res: Res<String> = match get("do") {
        "ask" => async {
            if get("kind") == "4" {
                let prompt = get("prompt").trim();
                let (title, say, text) = match crate::director::invent_surprise(&app, h.id, prompt).await? {
                    Some(v) => v,
                    None => {
                        let clean: String = prompt.chars().filter(|c| !c.is_control()).take(24).collect();
                        let t = if clean.is_empty() { "Mystery surprise".into() } else { clean };
                        (t.clone(), "surprise!".into(), format!("Tried something new and unexpected: {t}!"))
                    }
                };
                let at = now();
                let date = app.local(at).format("%Y-%m-%d").to_string();
                let home = app.home(h.id)?;
                crate::life::save_ai_moment(&home, crate::life::Moment { at, date, kind: "ai".into(), title: title.clone(), text, pic_id: None, ai: true })?;
                app.push(h.id, Push::Send(json!({"type":"ctrl","cmd":"say","arg":0,"say":say}).to_string()));
                return Ok(alert("success", &format!("Added '{title}' to his Life tab and sent to stick!")));
            }
            if get("kind") == "3" {
                let tries = generate_places(get("prompt"));
                app.home(h.id)?.set("maker_place_tries", Some(&serde_json::to_string(&tries)?))?;
                app.home(h.id)?.set("maker_tries", None)?;
                return Ok(alert("success", "Three places ready below."));
            }
            let kind = match get("kind") {
                "1" => "toy",
                "2" => "furniture",
                _ => "clothes",
            };
            let tries = generate_tries(get("prompt"), kind);
            app.home(h.id)?.set("maker_tries", Some(&serde_json::to_string(&tries)?))?;
            app.home(h.id)?.set("maker_place_tries", None)?;
            Ok(alert("success", "Three tries ready below."))
        }
        .await,
        "give_place" => (|| {
            let place = CustomPlace {
                name: get("name").trim().chars().take(24).collect(),
                by: if get("by") == "boat" { "boat".into() } else { "plane".into() },
                seed: get("seed").parse::<u32>().unwrap_or(1).max(1),
                wall: get("wall").parse::<u16>().unwrap_or(0x3A28),
                floor: get("floor").parse::<u16>().unwrap_or(0x1924),
                accent: get("acc").parse::<u16>().unwrap_or(0x4E88),
                ..Default::default()
            };
            give_place(&app, h.id, place)?;
            app.home(h.id)?.set("maker_place_tries", None)?;
            Ok(alert("success", "Sent place to his stick!"))
        })(),
        "give" => (|| {
            let w = get("w").parse::<usize>().unwrap_or(16).clamp(4, 24);
            let hh = get("h").parse::<usize>().unwrap_or(12).clamp(4, 24);
            let rows: Vec<String> = get("rows").lines().map(String::from).collect();
            let thing = Thing {
                name: get("name").trim().chars().take(24).collect(),
                kind: get("kind").into(),
                w,
                h: hh,
                pal: DEFAULT_PAL,
                rows,
                ..Default::default()
            };
            give(&app, h.id, thing)?;
            app.home(h.id)?.set("maker_tries", None)?;
            Ok(alert("success", "Sent to his stick!"))
        })(),
        _ => Err("unknown maker action".into()),
    };
    let above = res.unwrap_or_else(|e| alert("danger", &e.to_string()));
    home_page(&app, &h, "maker", "", &above).into_response()
}
