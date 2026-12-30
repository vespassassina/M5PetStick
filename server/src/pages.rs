//! What anyone at home may look at: the Hub, a pet's blog, its slideshow.

use crate::app::{App, HomeRow};
use crate::html::{esc, icon, icon_link, page};
use crate::store::{now, Picture};
use axum::extract::{Path, Query, State};
use axum::http::{header, HeaderMap, StatusCode};
use axum::response::{Html, IntoResponse, Response};
use std::collections::HashMap;

fn missing() -> Response {
    (StatusCode::NOT_FOUND, page("Nobody here", "", "")).into_response()
}

fn shown(app: &App, slug: &str) -> Option<HomeRow> {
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
            r#"{picture}<div class="row">{}<h4>{}</h4><span class="badge">{}</span></div><small>{}</small>"#,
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
    format!(r#"<a class="card" href="/p/{}" data-id="{}">{inside}</a>"#, h.slug, h.id)
}

/// Dragging sorts the cards. Only the one with the password can keep the order.
const SORT: &str = r#"<script>
let held;const cards=document.querySelector('.cards');
for(const c of cards.querySelectorAll('[data-id]')){c.draggable=true;
c.ondragstart=()=>held=c;c.ondragover=e=>{e.preventDefault();if(held&&held!==c){const r=c.getBoundingClientRect();
cards.insertBefore(held,e.clientX<r.left+r.width/2?c:c.nextSibling)}};
c.ondragend=()=>fetch('/system/order',{method:'POST',headers:{'content-type':'application/x-www-form-urlencoded'},
body:'ids='+[...cards.querySelectorAll('[data-id]')].map(x=>x.dataset.id).join(',')});}
</script>"#;

pub async fn hub(State(app): State<App>) -> Html<String> {
    let homes = app.homes().unwrap_or_default();
    let mut body = String::from(r#"<div class="cards">"#);
    for h in homes.iter().filter(|h| !h.aside && !h.hidden) {
        body.push_str(&card(&app, h));
    }
    body.push_str(&format!(r#"<a class="card nothing" href="/add" title="Add a pet" aria-label="Add a pet">{}</a></div>{SORT}"#, icon("plus")));
    page("Hub", &icon_link("/system", "cog", "System"), &body)
}

fn post(app: &App, slug: &str, p: &Picture) -> String {
    format!(
        r#"<article class="card{}"><img class="picture" src="/p/{slug}/pic/{}.png" alt="{}" loading="lazy"><p>{}</p><small>{}{}{}</small></article>"#,
        if p.hidden { " hidden-one" } else { "" },
        p.id,
        esc(&p.line),
        esc(&p.line),
        esc(&p.place),
        if p.place.is_empty() { "" } else { " · " },
        when(app, p.at),
    )
}

const ALBUMS: [&str; 3] = ["adventures", "friends", "discoveries"];

pub async fn blog(State(app): State<App>, Path(slug): Path<String>, Query(q): Query<HashMap<String, String>>) -> Response {
    let Some(h) = shown(&app, &slug) else { return missing() };
    let album = q.get("album").map(String::as_str).filter(|a| ALBUMS.contains(a));
    let out = (|| -> crate::store::Res<Html<String>> {
        let home = app.home(h.id)?;
        let pets = home.pets()?;
        let now_gen = pets.first().map_or(0, |p| p.gen);
        let name = pets.first().map_or_else(|| h.slug.clone(), |p| p.name.clone());
        let pictures = home.pictures(album)?;
        let news = home.history("", 40)?;
        let tab = |a: Option<&str>, word: &str| {
            let href = a.map_or(format!("/p/{slug}"), |a| format!("/p/{slug}?album={a}"));
            let here = if a == album { " aria-current=\"page\"" } else { "" };
            format!(r#"<a class="btn btn-ghost" href="{href}"{here}>{word}</a>"#)
        };
        let mut body = format!(r#"<div class="tabs">{}"#, tab(None, "All"));
        body.push_str(&tab(Some("adventures"), "Adventures"));
        body.push_str(&tab(Some("friends"), "Friends"));
        body.push_str(&tab(Some("discoveries"), "Discoveries"));
        body.push_str(r#"</div><div class="feed">"#);
        // Pictures and the days' lines, newest first.
        let mut feed: Vec<(i64, String)> =
            pictures.iter().filter(|p| !p.hidden && p.gen == now_gen).map(|p| (p.at, post(&app, &slug, p))).collect();
        if album.is_none() {
            for n in news.iter().filter(|n| n.gen == now_gen && !n.line.is_empty() && n.what != "snap") {
                feed.push((n.at, format!(r#"<article class="card"><p>{}</p><small>{}</small></article>"#, esc(&n.line), when(&app, n.at))));
            }
        }
        feed.sort_by_key(|f| std::cmp::Reverse(f.0));
        body.extend(feed.into_iter().map(|f| f.1));
        for past in pets.iter().skip(1) {
            body.push_str(&format!(r#"<details class="card"><summary>{} {}</summary><div class="feed">"#, icon("star"), esc(&past.name)));
            body.extend(pictures.iter().filter(|p| !p.hidden && p.gen == past.gen).map(|p| post(&app, &slug, p)));
            body.push_str("</div></details>");
        }
        body.push_str("</div>");
        let nav = icon_link(&format!("/p/{slug}/show"), "play", "Slideshow") + &icon_link(&format!("/h/{slug}"), "cog", "System");
        Ok(page(&name, &nav, &body))
    })();
    match out {
        Ok(p) => p.into_response(),
        Err(e) => page(&h.slug, "", &format!(r#"<div class="alert alert-danger" data-broken>{}</div>"#, esc(&e.to_string()))).into_response(),
    }
}

const SLIDES: &str = r#"<script>
const s=[...document.querySelectorAll('figure')];let i=0,t;
function go(d){s[i].hidden=true;i=(i+d+s.length)%s.length;s[i].hidden=false;clearTimeout(t);t=setTimeout(()=>go(1),8000)}
if(s.length){go(0)}
let x;addEventListener('keydown',e=>{if(e.key==='ArrowRight'||e.key===' ')go(1);if(e.key==='ArrowLeft')go(-1);if(e.key==='Escape')history.back()});
addEventListener('pointerdown',e=>x=e.clientX);addEventListener('pointerup',e=>{const d=e.clientX-x;if(Math.abs(d)>40&&s.length)go(d<0?1:-1)});
document.querySelector('[data-full]').onclick=()=>document.documentElement.requestFullscreen?.();
</script>"#;

pub async fn show(State(app): State<App>, Path(slug): Path<String>) -> Response {
    let Some(h) = shown(&app, &slug) else { return missing() };
    let pictures = app.home(h.id).and_then(|home| home.pictures(None)).unwrap_or_default();
    let mut body = String::from(r#"<div class="show">"#);
    for p in pictures.iter().filter(|p| !p.hidden) {
        body.push_str(&format!(
            r#"<figure hidden><img src="/p/{slug}/pic/{}.png" alt="{}" draggable="false"><figcaption>{} <small>{}</small></figcaption></figure>"#,
            p.id,
            esc(&p.line),
            esc(&p.line),
            when(&app, p.at),
        ));
    }
    body.push_str(&format!(
        r#"<div class="over row"><button class="btn btn-ghost" data-full title="Full screen" aria-label="Full screen">{}</button>{}</div></div>{SLIDES}"#,
        icon("play"),
        icon_link(&format!("/p/{slug}"), "back", "Back"),
    ));
    page("Slideshow", "", &body).into_response()
}

pub async fn picture(State(app): State<App>, headers: HeaderMap, Path((slug, file)): Path<(String, String)>) -> Response {
    let owner = crate::system::session(&headers).is_some_and(|s| app.logged_in(s));
    let id = file.strip_suffix(".png").and_then(|f| f.parse::<i64>().ok());
    match (shown(&app, &slug), id) {
        (Some(h), Some(id)) => match app.home(h.id).and_then(|home| home.picture_file(id, owner)) {
            Ok(b) => ([(header::CONTENT_TYPE, "image/png")], b).into_response(),
            Err(_) => missing(),
        },
        _ => missing(),
    }
}
