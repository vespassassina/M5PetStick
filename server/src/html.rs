//! The page around every page, its style and its icons.

use axum::http::header;
use axum::response::{Html, IntoResponse};

/// Anything that came from a stick or a form goes through this on the way to a page.
pub fn esc(s: &str) -> String {
    s.replace('&', "&amp;").replace('<', "&lt;").replace('>', "&gt;").replace('"', "&quot;").replace('\'', "&#39;")
}

pub async fn style() -> impl IntoResponse {
    let css = concat!(include_str!("../../design/tokens.css"), include_str!("../../design/base.css"), include_str!("app.css"));
    ([(header::CONTENT_TYPE, "text/css")], css)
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
        "out" => r#"<path d="M14 4H5v16h9M10 12h11M17 8l4 4-4 4"/>"#,
        _ => "",
    };
    format!(r#"<svg class="icon" viewBox="0 0 24 24" aria-hidden="true">{path}</svg>"#)
}

/// A button or link that is only an icon: its word is the tooltip.
pub fn icon_link(href: &str, name: &str, word: &str) -> String {
    format!(r#"<a class="btn btn-ghost" href="{}" title="{word}" aria-label="{word}">{}</a>"#, esc(href), icon(name))
}

/// `nav` is what sits at the right of the top bar.
pub fn page(title: &str, nav: &str, body: &str) -> Html<String> {
    Html(format!(
        r#"<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>{}</title><link rel="stylesheet" href="/style.css"></head><body>
<header class="bar"><a class="btn btn-ghost" href="/" title="Hub" aria-label="Hub">{}</a><h4>{}</h4><nav>{nav}</nav></header>
<main>{body}</main></body></html>"#,
        esc(title),
        icon("home"),
        esc(title),
    ))
}
