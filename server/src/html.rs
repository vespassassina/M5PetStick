//! The page around every page, its style and its icons.

use axum::http::header;
use axum::response::{Html, IntoResponse};

/// Anything that came from a stick or a form goes through this on the way to a page.
pub fn esc(s: &str) -> String {
    s.replace('&', "&amp;").replace('<', "&lt;").replace('>', "&gt;").replace('"', "&quot;").replace('\'', "&#39;")
}

pub async fn style() -> impl IntoResponse {
    let css = concat!(include_str!("../../design/tokens.css"), include_str!("../../design/base.css"), include_str!("../../design/brand.css"), include_str!("app.css"), include_str!("site.css")).to_string() + &crate::look::css();
    ([(header::CONTENT_TYPE, "text/css")], css)
}

/// Crisp pixel-art Pip favicon & app icon (SVG, scales cleanly on tabs and phone home screens).
pub async fn favicon() -> impl IntoResponse {
    let svg = r##"<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 32" shape-rendering="crispEdges">
<rect width="32" height="32" rx="7" fill="#222b4f"/>
<rect x="2" y="2" width="28" height="28" rx="5" fill="#7ec8f2"/>
<rect x="2" y="22" width="28" height="8" fill="#4fae4a"/>
<rect x="9" y="7" width="4" height="5" fill="#e06a3b"/><rect x="19" y="7" width="4" height="5" fill="#e06a3b"/>
<rect x="8" y="11" width="16" height="13" fill="#ff9452"/>
<rect x="10" y="13" width="12" height="9" fill="#ffb37a"/>
<rect x="11" y="15" width="3" height="3" fill="#1c2238"/><rect x="18" y="15" width="3" height="3" fill="#1c2238"/>
<rect x="12" y="15" width="1" height="1" fill="#ffffff"/><rect x="19" y="15" width="1" height="1" fill="#ffffff"/>
<rect x="14" y="19" width="4" height="2" fill="#1c2238"/>
<rect x="2" y="2" width="28" height="28" rx="5" fill="none" stroke="#ffd447" stroke-width="2"/>
</svg>"##;
    ([(header::CONTENT_TYPE, "image/svg+xml")], svg)
}

pub async fn manifest() -> impl IntoResponse {
    let json = r##"{"name":"M5PetStick","short_name":"PetStick","start_url":"/","display":"standalone","background_color":"#11162b","theme_color":"#222b4f","icons":[{"src":"/favicon.svg","sizes":"any","type":"image/svg+xml","purpose":"any maskable"}]}"##;
    ([(header::CONTENT_TYPE, "application/manifest+json")], json)
}

pub fn icon(name: &str) -> String {
    let path = match name {
        "home" => r#"<path d="M3 11l9-8 9 8M5 10v10h14V10"/>"#,
        "cog" => r#"<circle cx="12" cy="12" r="3"/><path d="M12 2v3M12 19v3M2 12h3M19 12h3M5 5l2 2M17 17l2 2M19 5l-2 2M7 17l-2 2"/>"#,
        "plus" => r#"<path d="M12 5v14M5 12h14"/>"#,
        "play" => r#"<path d="M7 5l12 7-12 7z"/>"#,
        "eye" => r#"<path d="M2 12s4-7 10-7 10 7 10 7-4 7-10 7S2 12 2 12z"/><circle cx="12" cy="12" r="3"/>"#,
        "eye-off" => r#"<path d="M3 3l18 18M10 6c7-1 12 6 12 6l-3 3M6 7c-2 2-4 5-4 5s4 7 10 7l4-1"/>"#,
        "trash" => r#"<path d="M4 7h16M9 7V4h6v3M6 7l1 13h10l1-13"/>"#,
        "book" => r#"<path d="M12 6c-2-2-5-2-9-1v13c4-1 7-1 9 1 2-2 5-2 9-1V5c-4-1-7-1-9 1zM12 6v13"/>"#,
        "grid" => r#"<path d="M4 4h7v7H4zM13 4h7v7h-7zM4 13h7v7H4zM13 13h7v7h-7z"/>"#,
        "tree" => r#"<path d="M12 21v-9M12 16l-5-4M12 14l5-4"/><circle cx="12" cy="6" r="3"/><circle cx="6" cy="10" r="2"/><circle cx="18" cy="8" r="2"/>"#,
        "star" => r#"<path d="M12 3l3 6 6 1-4 5 1 6-6-3-6 3 1-6-4-5 6-1z"/>"#,
        "down" => r#"<path d="M12 4v12M7 11l5 5 5-5M4 20h16"/>"#,
        "back" => r#"<path d="M15 5l-7 7 7 7"/>"#,
        "next" => r#"<path d="M9 5l7 7-7 7"/>"#,
        "help" => r#"<circle cx="12" cy="12" r="9"/><path d="M9.5 9a2.5 2.5 0 1 1 3.5 2.3c-.7.3-1 .9-1 1.7"/><path d="M12 17h.01"/>"#,
        "info" => r#"<circle cx="12" cy="12" r="9"/><path d="M12 11v6M12 7.5h.01"/>"#,
        "out" => r#"<path d="M14 4H5v16h9M10 12h11M17 8l4 4-4 4"/>"#,
        "sun" => r#"<circle cx="12" cy="12" r="4" fill="currentColor"/><path d="M12 2v2M12 20v2M4.9 4.9l1.4 1.4M17.7 17.7l1.4 1.4M2 12h2M20 12h2M4.9 19.1l1.4-1.4M17.7 6.3l1.4-1.4"/>"#,
        "moon" => r#"<path d="M20 14.5A8 8 0 1 1 9.5 4a6.5 6.5 0 0 0 10.5 10.5z"/>"#,
        _ => "",
    };
    format!(r#"<svg class="icon" viewBox="0 0 24 24" aria-hidden="true">{path}</svg>"#)
}

/// A button or link that is only an icon: its word is the tooltip.
pub fn word_link(href: &str, name: &str, word: &str) -> String {
    format!(r#"<a class="btn btn-ghost nav-word" href="{href}" title="{word}">{}<span>{word}</span></a>"#, icon(name))
}

/// A small "i" that holds what would otherwise be a line of explaining.
pub fn info(words: &str) -> String {
    format!(r#"<button class="btn btn-ghost icon-btn info" type="button" popovertarget="{0}" title="{1}" aria-label="About this">{2}</button><div class="tip card" id="{0}" popover>{1}</div>"#, tip_id(words), esc(words), icon("info"))
}

fn tip_id(words: &str) -> String {
    format!("tip{:x}", words.bytes().fold(0u32, |a, b| a.wrapping_mul(31).wrapping_add(b.into())))
}

pub fn icon_link(href: &str, name: &str, word: &str) -> String {
    format!(r#"<a class="btn btn-ghost icon-btn" href="{}" title="{word}" aria-label="{word}">{}</a>"#, esc(href), icon(name))
}

const THEME_INIT: &str = r#"<script>(()=>{const t=localStorage.getItem('theme');if(t==='dark'||t==='light')document.documentElement.dataset.theme=t;})()</script>"#;
const THEME_TOGGLE: &str = r#"<script>document.querySelector('[data-theme-toggle]')?.addEventListener('click',()=>{const r=document.documentElement;const dark=r.dataset.theme==='dark'||(!r.dataset.theme&&matchMedia('(prefers-color-scheme:dark)').matches);r.dataset.theme=dark?'light':'dark';localStorage.setItem('theme',r.dataset.theme);});</script>"#;

/// `nav` is what sits at the right of the top bar.
pub fn page(title: &str, nav: &str, body: &str) -> Html<String> {
    page_look(title, nav, body, "")
}

/// A page wearing a pet's colours.
pub fn page_look(title: &str, nav: &str, body: &str, look: &str) -> Html<String> {
    let toggle = format!(
        r#"<button class="btn btn-ghost icon-btn theme-btn" type="button" data-theme-toggle title="Day or night" aria-label="Switch theme"><span class="i-moon">{}</span><span class="i-sun">{}</span></button>"#,
        icon("moon"),
        icon("sun"),
    );
    Html(format!(
        r##"<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#222b4f"><link rel="icon" type="image/svg+xml" href="/favicon.svg"><link rel="apple-touch-icon" href="/favicon.svg"><link rel="manifest" href="/manifest.json">
<title>{}</title>{THEME_INIT}<link rel="stylesheet" href="/style.css"></head><body{}>
<header class="bar"><a class="btn btn-ghost icon-btn" href="/" title="Hub" aria-label="Hub">{}</a><h4 class="bar-title">{}</h4><nav>{toggle}{nav}</nav></header>
<main>{body}</main>{THEME_TOGGLE}</body></html>"##,
        esc(title),
        if look.is_empty() { String::new() } else { format!(r#" data-look="{look}""#) },
        icon("home"),
        esc(title),
    ))
}
