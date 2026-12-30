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
    let tries: Vec<Thing> = app.home(h.id)?.get("maker_tries")?.and_then(|s| serde_json::from_str(&s).ok()).unwrap_or_default();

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

    let mut shelf_html = String::new();
    for t in items.iter().rev() {
        shelf_html.push_str(&format!(
            r#"<div class="card"><div class="row">{}<div><b>{}</b><br><small>{}</small></div></div></div>"#,
            preview_svg(t, false),
            esc(&t.name),
            esc(&t.kind),
        ));
    }

    Ok(format!(
        r#"<form method="post" action="{base}" class="form card"><h3>Ask the Maker</h3><small>Free of shells. Works offline or with Brain.</small>{}{}{}{}</form>
<div class="cards">{tries_html}</div>
<h3>His shelf ({}/{MAX_THINGS})</h3><div class="cards">{shelf_html}</div>"#,
        hidden("do", "ask"),
        field("What should we make?", "prompt", "text", r#"required placeholder="a red pirate hat""#),
        choice("Kind", "kind", 0, &[(0, "Clothes (hat)"), (1, "Toy"), (2, "Furniture")]),
        button("Make 3 tries", "primary"),
        items.len(),
    ))
}

pub async fn act(_: Admin, State(app): State<App>, Path(slug): Path<String>, Form(f): Form<HashMap<String, String>>) -> Response {
    let Some(h) = app.by_slug(&slug) else { return missing() };
    let get = |k: &str| f.get(k).map(String::as_str).unwrap_or("");
    let res: Res<String> = match get("do") {
        "ask" => (|| {
            let kind = match get("kind") {
                "1" => "toy",
                "2" => "furniture",
                _ => "clothes",
            };
            let tries = generate_tries(get("prompt"), kind);
            app.home(h.id)?.set("maker_tries", Some(&serde_json::to_string(&tries)?))?;
            Ok(alert("success", "Three tries ready below."))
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
