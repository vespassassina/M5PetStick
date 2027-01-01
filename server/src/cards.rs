//! Sprint 30.3: Collectible Encounter Cards (HTML binder + downloadable SVG trading cards).

use crate::app::App;
use crate::html::esc;
use crate::pages::{answer, gathered, missing, pet_page, profile, shown};
use crate::store::{News, Pet};
use axum::extract::{Path, State};
use axum::http::{header, StatusCode};
use axum::response::{Html, IntoResponse, Response};

#[derive(Clone)]
pub struct Card {
    pub num: usize,
    pub rarity: &'static str, // "Legendary" | "Epic" | "Rare"
    pub title: String,
    pub subtitle: String,
    pub date: String,
    pub pet_name: String,
    pub badge: String,
}

fn collect(app: &App, pet: Option<&Pet>, name: &str, news: &[News]) -> Vec<Card> {
    let mut out = Vec::new();
    let push = |out: &mut Vec<Card>, rarity: &'static str, title: String, subtitle: String, date: String, badge: String| {
        if out.len() >= 48 {
            return;
        }
        let num = out.len() + 1;
        out.push(Card { num, rarity, title, subtitle, date, pet_name: name.to_string(), badge });
    };

    if let Some(p) = pet {
        if p.state["shiny"].as_bool().unwrap_or(false) {
            push(&mut out, "Legendary", "Shiny Hatch".into(), "1-in-64 Golden Shimmer Variant".into(), app.local(p.first).format("%Y-%m-%d").to_string(), "SHINY".into());
        }
        if let Some(evo) = p.state["evo"].as_str().filter(|s| !s.is_empty()) {
            push(&mut out, "Epic", format!("{evo} Evolution"), format!("{name} grew into a {evo}"), app.local(p.last).format("%Y-%m-%d").to_string(), evo.to_uppercase());
        }
        let critters = (p.state["critters"].as_u64().unwrap_or(0) & 0x0FFF).count_ones();
        if critters > 0 {
            push(&mut out, if critters >= 6 { "Legendary" } else { "Epic" }, format!("Critter Friend ({critters}/12)"), "Befriended wild critters on walks".into(), app.local(p.last).format("%Y-%m-%d").to_string(), "DEX".into());
        }
        let wishes = p.state["wishes"].as_u64().unwrap_or(0);
        if wishes > 0 {
            push(&mut out, "Epic", format!("Star Wisher ×{wishes}"), "Wished on a midnight shooting star".into(), app.local(p.last).format("%Y-%m-%d").to_string(), "STAR".into());
        }
    }

    for n in news {
        let line = n.line.as_str();
        let lower = line.to_ascii_lowercase();
        let date = app.local(n.at).format("%Y-%m-%d").to_string();
        if n.what == "pet_left" || lower.contains("space") {
            push(&mut out, "Legendary", "Into Space".into(), line.into(), date, "SPACE".into());
        } else if lower.contains("pope") || lower.contains("elon") || lower.contains("dalai") || lower.contains("president") {
            push(&mut out, "Legendary", "VIP Encounter".into(), line.into(), date, "VIP".into());
        } else if lower.contains("wonder") || lower.contains("pyramid") || lower.contains("colosseum") || lower.contains("taj") {
            push(&mut out, "Legendary", "World Wonder".into(), line.into(), date, "WONDER".into());
        } else if lower.contains("quantum") || n.what == "pet_grad" {
            push(&mut out, "Epic", "Scholar Milestone".into(), if line.is_empty() { "Graduated with honors".into() } else { line.into() }, date, "UNI".into());
        } else if n.what == "pet_wed" || lower.contains("married") {
            push(&mut out, "Epic", "Wedding Day".into(), if line.is_empty() { "Got married!".into() } else { line.into() }, date, "LOVE".into());
        } else if n.what == "pet_fish" || lower.contains("fish") {
            push(&mut out, "Rare", "Big Catch".into(), if line.is_empty() { "Landed a prized fish".into() } else { line.into() }, date, "FISH".into());
        } else if n.what == "pet_found" || lower.contains("neighborhood") {
            push(&mut out, "Rare", "Discovery".into(), if line.is_empty() { "Explored somewhere new".into() } else { line.into() }, date, "FIND".into());
        }
    }
    out
}

fn card_svg(c: &Card) -> String {
    let (frame, accent, bg) = match c.rarity {
        "Legendary" => ("#ffd447", "#ff9f1c", "#1a213d"),
        "Epic" => ("#e06a3b", "#ff9466", "#232c4f"),
        _ => ("#4fae4a", "#7ec8f2", "#1c2541"),
    };
    let title = esc(&c.title);
    let sub = esc(&c.subtitle.chars().take(36).collect::<String>());
    let name = esc(&c.pet_name);
    let badge = esc(&c.badge);
    let date = esc(&c.date);
    format!(
        r##"<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 320 440" width="320" height="440">
  <rect width="320" height="440" rx="18" fill="{frame}"/>
  <rect x="10" y="10" width="300" height="420" rx="12" fill="{bg}"/>
  <rect x="20" y="20" width="280" height="36" rx="8" fill="#11162b"/>
  <text x="32" y="43" fill="{frame}" font-family="monospace" font-size="14" font-weight="bold">#{num:03} · {rarity}</text>
  <text x="288" y="43" text-anchor="end" fill="#ffffff" font-family="monospace" font-size="13">{badge}</text>
  <rect x="20" y="68" width="280" height="190" rx="10" fill="#11162b" stroke="{accent}" stroke-width="3"/>
  <polygon points="160,96 174,136 216,136 182,160 194,200 160,176 126,200 138,160 104,136 146,136" fill="{frame}"/>
  <circle cx="160" cy="152" r="14" fill="{accent}"/>
  <text x="160" y="238" text-anchor="middle" fill="#b3bddb" font-family="monospace" font-size="13">{name}</text>
  <text x="24" y="294" fill="#ffffff" font-family="sans-serif" font-size="20" font-weight="bold">{title}</text>
  <text x="24" y="324" fill="#b3bddb" font-family="sans-serif" font-size="13">{sub}</text>
  <line x1="20" y1="382" x2="300" y2="382" stroke="{frame}" stroke-opacity="0.35" stroke-width="2"/>
  <text x="24" y="408" fill="#7c88ad" font-family="monospace" font-size="12">M5PetStick Collectible</text>
  <text x="296" y="408" text-anchor="end" fill="{frame}" font-family="monospace" font-size="12">{date}</text>
</svg>"##,
        num = c.num,
        rarity = c.rarity.to_uppercase(),
    )
}

pub async fn page(State(app): State<App>, Path(slug): Path<String>) -> Response {
    let Some(h) = shown(&app, &slug) else { return missing() };
    let out = (|| -> crate::store::Res<Html<String>> {
        let home = app.home(h.id)?;
        let (pets, pictures, name) = gathered(&home, &slug)?;
        let now_gen = pets.first().map_or(0, |p| p.gen);
        let mine: Vec<_> = pictures.iter().filter(|p| p.gen == now_gen).cloned().collect();
        let mut news = home.history("", 1000)?;
        news.retain(|n| n.gen == now_gen);
        let list = collect(&app, pets.first(), &name, &news);
        let mut body = profile(&app, &h, pets.first(), &name, &mine, "/cards");
        if list.is_empty() {
            body.push_str(r#"<div class="card"><p>No encounter cards minted yet. Walk, fish, travel, and meet VIPs to unlock Legendary, Epic, and Rare cards.</p></div>"#);
        } else {
            body.push_str(r#"<div class="cards">"#);
            for (i, c) in list.iter().enumerate() {
                let tone = match c.rarity { "Legendary" => "warning", "Epic" => "accent", _ => "success" };
                body.push_str(&format!(
                    r#"<article class="card sys-card"><div class="row sys-row"><span class="badge badge-{tone}">#{:03} · {}</span><span class="badge">{}</span></div><h3>{}</h3><small class="hint">{}</small><div class="row sys-row"><small class="hint">{}</small><a class="btn btn-secondary" href="/p/{slug}/card/{i}.svg" download="{slug}-card-{:03}.svg">Download SVG</a></div></article>"#,
                    c.num, c.rarity, esc(&c.badge), esc(&c.title), esc(&c.subtitle), esc(&c.date), c.num
                ));
            }
            body.push_str("</div>");
        }
        Ok(pet_page(&app, &h, pets.first(), &name, &mine, &body))
    })();
    answer(&h, out)
}

pub async fn svg(State(app): State<App>, Path((slug, file)): Path<(String, String)>) -> Response {
    let Some(h) = shown(&app, &slug) else { return missing() };
    let Some(idx) = file.strip_suffix(".svg").and_then(|s| s.parse::<usize>().ok()) else {
        return StatusCode::NOT_FOUND.into_response();
    };
    let Ok(home) = app.home(h.id) else { return StatusCode::INTERNAL_SERVER_ERROR.into_response() };
    let Ok((pets, _pics, name)) = gathered(&home, &slug) else { return StatusCode::INTERNAL_SERVER_ERROR.into_response() };
    let now_gen = pets.first().map_or(0, |p| p.gen);
    let mut news = home.history("", 1000).unwrap_or_default();
    news.retain(|n| n.gen == now_gen);
    let list = collect(&app, pets.first(), &name, &news);
    let Some(card) = list.get(idx) else { return StatusCode::NOT_FOUND.into_response() };
    ([(header::CONTENT_TYPE, "image/svg+xml; charset=utf-8")], card_svg(card)).into_response()
}
