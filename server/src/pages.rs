//! What anyone at home may look at: the Hub, a pet's blog, its slideshow.

use crate::app::{App, HomeRow};
use crate::diary;
use crate::guide;
use crate::system::{form, hidden, session};
use crate::html::{esc, icon, icon_link, word_link, page, page_look};
use crate::store::{now, Home, News, Pet, Picture};
use axum::extract::{Path, Query, State};
use axum::http::{header, HeaderMap, StatusCode};
use axum::response::{Html, IntoResponse, Response};
use chrono::{Datelike, NaiveDate};
use std::collections::{BTreeMap, HashMap};

pub(crate) fn missing() -> Response {
    (StatusCode::NOT_FOUND, page("Nobody here", "", "")).into_response()
}

pub(crate) fn shown(app: &App, slug: &str) -> Option<HomeRow> {
    app.by_slug(slug).filter(|h| !h.aside)
}

fn when(app: &App, at: i64) -> String {
    app.local(at).format("%Y-%m-%d %H:%M").to_string()
}

/// Here now, away for less than a day, or not heard from.
pub fn dot(app: &App, h: &HomeRow) -> String {
    let (class, word) = if app.online(h.id) {
        ("dot dot-here", "here")
    } else if h.seen > now() - 86400 {
        ("dot dot-away", "away")
    } else {
        ("dot", "not heard")
    };
    format!(r#"<span class="{class}" title="{word}"></span>"#)
}

fn card(app: &App, h: &HomeRow) -> String {
    let inside = (|| -> crate::store::Res<String> {
        let home = app.home(h.id)?;
        let pet = home.pet()?;
        let latest = home.pictures(None)?.into_iter().find(|p| !p.hidden);
        let picture = match latest {
            Some(p) => format!(r#"<img class="picture" src="/p/{}/pic/{}.png" alt="">"#, h.slug, p.id),
            None => r#"<div class="picture nothing">·</div>"#.into(),
        };
        let (name, stage, doing) = match &pet {
            Some(p) => (p.name.clone(), p.stage.clone(), p.state["doing"].as_str().unwrap_or("").to_string()),
            None => ("new".into(), String::new(), String::new()),
        };
        Ok(format!(
            r#"<div class="bezel">{picture}</div><div class="card-meta"><div class="row">{}<h4>{}</h4><span class="badge badge-accent">{}</span></div><small class="doing">{}</small></div>"#,
            dot(app, h),
            esc(&name),
            esc(&stage),
            esc(&doing),
        ))
    })();
    let inside = inside.unwrap_or_else(|e| {
        format!(
            r#"<h4>{}</h4><div class="alert alert-danger" data-broken>{}. Restore it from a full backup.</div>"#,
            esc(&h.slug),
            esc(&e.to_string())
        )
    });
    format!(r#"<a class="card" href="/p/{}" data-id="{}" data-look="{}">{inside}</a>"#, h.slug, h.id, crate::look::of(app, h).key)
}

/// Dragging sorts the cards on desktop. On phones, touch scrolls cleanly.
const SORT: &str = r#"<script>
if(matchMedia('(pointer:fine)').matches){let held;const cards=document.querySelector('.cards');
for(const c of cards.querySelectorAll('[data-id]')){c.draggable=true;
c.ondragstart=()=>held=c;c.ondragover=e=>{e.preventDefault();if(held&&held!==c){const r=c.getBoundingClientRect();
cards.insertBefore(held,e.clientX<r.left+r.width/2?c:c.nextSibling)}};
c.ondragend=()=>fetch('/system/order',{method:'POST',headers:{'content-type':'application/x-www-form-urlencoded'},
body:'ids='+[...cards.querySelectorAll('[data-id]')].map(x=>x.dataset.id).join(',')});}}
</script>"#;

pub async fn hub(State(app): State<App>) -> Html<String> {
    let homes = app.homes().unwrap_or_default();
    let mut body = String::from(r#"<div class="cards">"#);
    for h in homes.iter().filter(|h| !h.aside && !h.hidden) {
        body.push_str(&card(&app, h));
    }
    body.push_str(&format!(r#"<a class="card nothing" href="/add" title="Add a pet" aria-label="Add a pet">{}</a></div>{SORT}"#, icon("plus")));
    page("Hub", &(word_link("/manual", "book", "Manual") + &word_link("/system", "cog", "Settings")), &body)
}

const ALBUMS: [&str; 3] = ["adventures", "friends", "discoveries"];

/// The top of his two pages: who he is, what he is doing, and the way between them.
pub(crate) fn profile(app: &App, h: &HomeRow, pet: Option<&Pet>, name: &str, pictures: &[Picture], on: &str) -> String {
    let slug = &h.slug;
    let face = match pictures.first() {
        Some(p) => format!(r#"<img class="face" src="/p/{slug}/pic/{}.png" alt="">"#, p.id),
        None => r#"<div class="face nothing">·</div>"#.into(),
    };
    let (stage, doing) = pet.map_or(("", ""), |p| (p.stage.as_str(), p.state["doing"].as_str().unwrap_or("")));
    let badge = if stage.is_empty() { String::new() } else { format!(r#"<span class="badge badge-accent">{}</span>"#, esc(stage)) };
    let shiny_badge = if pet.is_some_and(|p| p.state["shiny"].as_bool().unwrap_or(false)) {
        r#"<span class="badge badge-warning">Shiny</span>"#
    } else {
        ""
    };
    let evo_badge = pet
        .and_then(|p| p.state["evo"].as_str())
        .filter(|s| !s.is_empty())
        .map_or(String::new(), |e| format!(r#"<span class="badge badge-success">{}</span>"#, esc(e)));
    let cards_link = format!(r#"<a class="btn btn-ghost" href="/p/{slug}/cards">Cards</a>"#);
    let tab = |path: &str, picture: &str, word: &str| {
        let here = if path == on { " aria-current=\"page\"" } else { "" };
        format!(r#"<a class="btn btn-ghost" href="/p/{slug}{path}"{here}>{}{word}</a>"#, icon(picture))
    };
    format!(
        r#"<section class="hero card"><div class="who">{face}<div class="who-info"><div class="row">{}<h2>{}</h2>{badge}{evo_badge}{shiny_badge}{cards_link}</div><small class="doing">{}</small></div></div><nav class="tabs pill-tabs">{}{}{}{}{}</nav></section>"#,
        dot(app, h),
        esc(name),
        esc(doing),
        tab("", "book", "Diary"),
        tab("/pics", "grid", "Photos"),
        tab("/life", "star", "Life"),
        tab("/tree", "tree", "Tree"),
        tab("/site", "home", "Website"),
    )
}

/// Three of a day's pictures; the rest are on the Pictures page.
fn strip(slug: &str, pictures: &[&Picture]) -> String {
    if pictures.is_empty() {
        return String::new();
    }
    let mut out = format!(r#"<div class="strip strip-{}">"#, pictures.len().min(3));
    for p in pictures.iter().take(3) {
        let words = esc(&p.line);
        out.push_str(&format!(r#"<a href="/p/{slug}/show#p{0}"><img class="picture" src="/p/{slug}/pic/{0}.png" alt="{words}" title="{words}" loading="lazy"></a>"#, p.id));
    }
    out.push_str("</div>");
    out
}

/// One post a day, newest first.
fn days(app: &App, slug: &str, news: &[News], pictures: &[Picture]) -> String {
    let mut all: BTreeMap<NaiveDate, (Vec<&News>, Vec<&Picture>)> = BTreeMap::new();
    for n in news.iter().rev() {
        all.entry(app.local(n.at).date_naive()).or_default().0.push(n);
    }
    for p in pictures {
        all.entry(app.local(p.at).date_naive()).or_default().1.push(p);
    }
    let mut out = String::new();
    for (day, (rows, shots)) in all.iter().rev() {
        let Some(entry) = diary::write(i64::from(day.num_days_from_ce()), rows, shots.len()) else { continue };
        out.push_str(&format!(
            r#"<article class="card post"><div class="post-head"><time class="badge">{day}</time><h3>{}</h3></div>{}<p>{}</p></article>"#,
            esc(&entry.title),
            strip(slug, shots),
            esc(&entry.text),
        ));
    }
    out
}

/// His pets, their pictures that may be seen, and the name on top.
pub(crate) fn gathered(home: &Home, slug: &str) -> crate::store::Res<(Vec<Pet>, Vec<Picture>, String)> {
    let pets = home.pets()?;
    let mut pictures = home.pictures(None)?;
    pictures.retain(|p| !p.hidden);
    let name = pets.first().map_or_else(|| slug.to_string(), |p| p.name.clone());
    Ok((pets, pictures, name))
}

/// `pet` and `pictures` are his, for the guide to his menus beside the page.
pub(crate) fn pet_page(app: &App, h: &HomeRow, pet: Option<&Pet>, name: &str, pictures: &[Picture], body: &str) -> Html<String> {
    let slug = &h.slug;
    let album = pictures.iter().any(|p| pet.is_some_and(|mine| mine.gen == p.gen));
    let guide = guide::aside(pet.map(|p| &p.state), album);
    let look = crate::look::of(app, h);
    let body = format!(r#"<div class="beside">{}{body}</div>{guide}"#, look.head());
    let nav = guide::button() + &icon_link(&format!("/p/{slug}/show"), "play", "Slideshow") + &icon_link("/manual", "book", "Manual") + &icon_link(&format!("/h/{slug}"), "cog", "Settings");
    page_look(name, &nav, &body, look.key)
}

pub(crate) fn answer(h: &HomeRow, out: crate::store::Res<Html<String>>) -> Response {
    match out {
        Ok(p) => p.into_response(),
        Err(e) => page(&h.slug, "", &format!(r#"<div class="alert alert-danger" data-broken>{}</div>"#, esc(&e.to_string()))).into_response(),
    }
}

pub async fn blog(State(app): State<App>, Path(slug): Path<String>) -> Response {
    let Some(h) = shown(&app, &slug) else { return missing() };
    let out = (|| -> crate::store::Res<Html<String>> {
        let home = app.home(h.id)?;
        let (pets, pictures, name) = gathered(&home, &slug)?;
        let now_gen = pets.first().map_or(0, |p| p.gen);
        let mine: Vec<Picture> = pictures.iter().filter(|p| p.gen == now_gen).cloned().collect();
        // Enough for some weeks of a busy pet.
        let mut news = home.history("", 600)?;
        news.retain(|n| n.gen == now_gen);
        let mut body = profile(&app, &h, pets.first(), &name, &mine, "");
        if let Some(mask) = pets.first().and_then(|p| p.state["critters"].as_u64()).filter(|&m| m > 0) {
            const NAMES: [&str; 12] = [
                "Firefly", "Pixel Fox", "Golden Crab", "Stag Beetle", "Moss Frog", "Cloud Moth",
                "Sand Gecko", "Starfish", "Red Panda", "Paper Crane", "Crystal Snail", "Moon Owl",
            ];
            let found = (mask & 0x0FFF).count_ones();
            let mut chips = String::new();
            for (i, cname) in NAMES.iter().enumerate() {
                if (mask & (1u64 << i)) != 0 {
                    chips.push_str(&format!(r#"<span class="badge badge-success">{cname}</span> "#));
                } else {
                    chips.push_str(r#"<span class="badge">???</span> "#);
                }
            }
            body.push_str(&format!(r#"<details class="card"><summary><b>Critter Dex</b> ({found} / 12)</summary><div class="row" style="margin-top:8px">{chips}</div></details>"#));
        }
        body.push_str(r#"<div class="feed">"#);
        body.push_str(&days(&app, &slug, &news, &mine));
        for past in pets.iter().skip(1) {
            let theirs: Vec<&Picture> = pictures.iter().filter(|p| p.gen == past.gen).collect();
            body.push_str(&format!(r#"<details class="card"><summary>{} {}</summary><div class="grid">{}</div></details>"#, icon("star"), esc(&past.name), tiles(&app, &slug, &theirs)));
        }
        body.push_str("</div>");
        Ok(pet_page(&app, &h, pets.first(), &name, &mine, &body))
    })();
    answer(&h, out)
}

/// A pet put aside is gone for visitors; his photos stay in the owner's reach.
fn for_photos(app: &App, slug: &str, headers: &HeaderMap) -> Option<HomeRow> {
    let owner = session(headers).is_some_and(|s| app.logged_in(s));
    app.by_slug(slug).filter(|h| owner || !h.aside)
}

fn tiles(app: &App, slug: &str, pictures: &[&Picture]) -> String {
    pictures
        .iter()
        .map(|p| {
            let words = esc(&p.line);
            let place = if p.place.is_empty() { String::new() } else { format!("{} · ", esc(&p.place)) };
            let link = if p.hidden { String::new() } else { format!(r#" href="/p/{slug}/show#p{}""#, p.id) };
            format!(
                r#"<a{link} title="{words} · {place}{1}"><img class="picture" src="/p/{slug}/pic/{0}.png" alt="{words}" loading="lazy"></a>"#,
                p.id,
                when(app, p.at),
            )
        })
        .collect()
}

pub async fn pictures(State(app): State<App>, Path(slug): Path<String>, Query(q): Query<HashMap<String, String>>, headers: HeaderMap) -> Response {
    let Some(h) = for_photos(&app, &slug, &headers) else { return missing() };
    let album = q.get("album").map(String::as_str).filter(|a| ALBUMS.contains(a));
    let out = (|| -> crate::store::Res<Html<String>> {
        let home = app.home(h.id)?;
        let (pets, pictures, name) = gathered(&home, &slug)?;
        let now_gen = pets.first().map_or(0, |p| p.gen);
        let own: Vec<Picture> = pictures.iter().filter(|p| p.gen == now_gen).cloned().collect();
        let mut body = profile(&app, &h, pets.first(), &name, &own, "/pics");
        let chip = |a: Option<&str>, word: &str| {
            let href = a.map_or(format!("/p/{slug}/pics"), |a| format!("/p/{slug}/pics?album={a}"));
            let here = if a == album { " aria-current=\"page\"" } else { "" };
            format!(r#"<a class="btn btn-ghost" href="{href}"{here}>{word}</a>"#)
        };
        body.push_str(r#"<nav class="tabs center">"#);
        body.push_str(&chip(None, "All"));
        body.push_str(&chip(Some("adventures"), "Adventures"));
        body.push_str(&chip(Some("friends"), "Friends"));
        body.push_str(&chip(Some("discoveries"), "Discoveries"));
        body.push_str("</nav>");
        let shots = home.pictures(album)?;
        let owner = session(&headers).is_some_and(|s| app.logged_in(s));
        let mine: Vec<&Picture> = shots.iter().filter(|p| (owner || !p.hidden) && p.gen == now_gen).collect();
        let earlier: Vec<&Picture> = shots.iter().filter(|p| owner && p.gen != now_gen).collect();
        if mine.is_empty() {
            body.push_str(&format!(r#"<div class="card nothing" title="No pictures yet">{}</div>"#, icon("grid")));
        } else if owner {
            body.push_str(&owned(&app, &slug, &mine));
        } else {
            body.push_str(&format!(r#"<div class="grid">{}</div>"#, tiles(&app, &slug, &mine)));
        }
        if !earlier.is_empty() {
            body.push_str(&format!(r#"<details class="card"><summary>Earlier pets</summary>{}</details>"#, owned(&app, &slug, &earlier)));
        }
        Ok(pet_page(&app, &h, pets.first(), &name, &own, &body))
    })();
    answer(&h, out)
}

/// The owner's photos, each with what he may do to it.
fn owned(app: &App, slug: &str, pictures: &[&Picture]) -> String {
    let mut out = String::from(r#"<div class="grid">"#);
    for p in pictures {
        let (op, eye, word) = if p.hidden { ("show", "eye-off", "Show") } else { ("hide", "eye", "Hide") };
        let act = |op: &str, i: &str, word: &str| {
            form(
                &format!("/h/{slug}/picture"),
                &format!(r#"{}{}<button class="btn btn-ghost icon-btn" title="{word}" aria-label="{word}">{}</button>"#, hidden("id", &p.id.to_string()), hidden("do", op), icon(i)),
            )
        };
        out.push_str(&format!(
            r#"<figure class="owned{}">{}<figcaption class="row">{}<details><summary class="btn btn-ghost icon-btn" title="Delete" aria-label="Delete">{}</summary>{}</details></figcaption></figure>"#,
            if p.hidden { " is-hidden" } else { "" },
            tiles(app, slug, &[*p]),
            act(op, eye, word),
            icon("trash"),
            act("delete", "trash", "Delete for good"),
        ));
    }
    out + "</div>"
}

const SLIDES: &str = r#"<script>
const s=[...document.querySelectorAll('figure')];let i=Math.max(0,s.findIndex(f=>'#'+f.id===location.hash)),t;
function go(d){s[i].hidden=true;i=(i+d+s.length)%s.length;s[i].hidden=false;clearTimeout(t);t=setTimeout(()=>go(1),8000)}
if(s.length){go(0)}
let x;addEventListener('keydown',e=>{if(e.key==='ArrowRight'||e.key===' ')go(1);if(e.key==='ArrowLeft')go(-1);if(e.key==='Escape')history.back()});
addEventListener('pointerdown',e=>x=e.clientX);addEventListener('pointerup',e=>{const d=e.clientX-x;if(Math.abs(d)>40&&s.length)go(d<0?1:-1)});
document.querySelector('[data-prev]')?.addEventListener('click',()=>s.length&&go(-1));
document.querySelector('[data-next]')?.addEventListener('click',()=>s.length&&go(1));
document.querySelector('[data-full]').onclick=()=>document.documentElement.requestFullscreen?.();
</script>"#;

pub async fn show(State(app): State<App>, Path(slug): Path<String>, headers: HeaderMap) -> Response {
    let Some(h) = for_photos(&app, &slug, &headers) else { return missing() };
    let pictures = app.home(h.id).and_then(|home| home.pictures(None)).unwrap_or_default();
    let mut body = String::from(r#"<div class="show">"#);
    for p in pictures.iter().filter(|p| !p.hidden) {
        body.push_str(&format!(
            r#"<figure id="p{0}" hidden><img src="/p/{slug}/pic/{0}.png" alt="{1}" draggable="false"><figcaption>{2} <small>{3}</small></figcaption></figure>"#,
            p.id,
            esc(&p.line),
            esc(&p.line),
            when(&app, p.at),
        ));
    }
    body.push_str(&format!(
        r#"<div class="over row"><button class="btn btn-ghost icon-btn" data-prev title="Previous" aria-label="Previous">{}</button><button class="btn btn-ghost icon-btn" data-next title="Next" aria-label="Next">{}</button><button class="btn btn-ghost icon-btn" data-full title="Full screen" aria-label="Full screen">{}</button>{}</div></div>{SLIDES}"#,
        icon("back"),
        icon("next"),
        icon("play"),
        icon_link(&format!("/p/{slug}"), "out", "Back"),
    ));
    page("Slideshow", "", &body).into_response()
}

pub async fn picture(State(app): State<App>, headers: HeaderMap, Path((slug, file)): Path<(String, String)>) -> Response {
    let owner = crate::system::session(&headers).is_some_and(|s| app.logged_in(s));
    let id = file.strip_suffix(".png").and_then(|f| f.parse::<i64>().ok());
    match (for_photos(&app, &slug, &headers), id) {
        (Some(h), Some(id)) => match app.home(h.id).and_then(|home| home.picture_file(id, owner)) {
            Ok(b) => ([(header::CONTENT_TYPE, "image/png")], b).into_response(),
            Err(_) => missing(),
        },
        _ => missing(),
    }
}
