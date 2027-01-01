//! The manual: `docs/MANUAL.md`, built into the Hub. It reads only the Markdown that file uses.

use crate::html::{esc, page};
use axum::response::Html;

const TEXT: &str = include_str!("../../docs/MANUAL.md");

pub async fn manual() -> Html<String> {
    let (body, sections) = render(TEXT);
    let toc: String = sections.iter().map(|(id, name)| format!(r##"<li><a href="#{id}">{name}</a></li>"##)).collect();
    page("Manual", "", &format!(r#"<div class="manual"><nav class="card toc"><ul>{toc}</ul></nav><article class="card">{body}</article></div>"#))
}

/// `**bold**`, `` `code` `` and `[words](link)`, in text already made safe.
fn inline(text: &str) -> String {
    let text = esc(text);
    let mut out = String::new();
    for (i, part) in text.split('`').enumerate() {
        if i % 2 == 1 {
            out.push_str(&format!("<code>{part}</code>"));
            continue;
        }
        for (j, part) in part.split("**").enumerate() {
            if j % 2 == 1 {
                out.push_str(&format!("<b>{part}</b>"));
            } else {
                out.push_str(&links(part));
            }
        }
    }
    out
}

fn links(text: &str) -> String {
    let mut out = String::new();
    let mut rest = text;
    while let Some((before, after)) = rest.split_once('[') {
        let Some((words, after)) = after.split_once("](") else { break };
        let Some((url, after)) = after.split_once(')') else { break };
        out.push_str(&format!(r#"{before}<a href="{url}">{words}</a>"#));
        rest = after;
    }
    out + rest
}

/// The page, and its sections as (anchor, name).
fn render(text: &str) -> (String, Vec<(String, String)>) {
    let (mut out, mut sections) = (String::new(), Vec::new());
    let mut open = ""; // the list or table being written
    let mut code = false;
    for line in text.lines() {
        if line.starts_with("```") {
            close(&mut out, &mut open);
            out.push_str(if code { "</pre>" } else { "<pre>" });
            code = !code;
            continue;
        }
        if code {
            out.push_str(&esc(line));
            out.push('\n');
            continue;
        }
        let number = line.split_once(". ").filter(|(n, _)| !n.is_empty() && n.bytes().all(|b| b.is_ascii_digit()));
        if let Some((_, item)) = number {
            start(&mut out, &mut open, "ol");
            out.push_str(&format!("<li>{}</li>", inline(item)));
        } else if let Some(item) = line.strip_prefix("- ") {
            start(&mut out, &mut open, "ul");
            out.push_str(&format!("<li>{}</li>", inline(item)));
        } else if let Some(row) = line.strip_prefix('|') {
            if row.starts_with("---") {
                continue;
            }
            let cell = if open == "table" { "td" } else { "th" };
            start(&mut out, &mut open, "table");
            out.push_str("<tr>");
            for value in row.trim_end_matches('|').split('|') {
                out.push_str(&format!("<{cell}>{}</{cell}>", inline(value.trim())));
            }
            out.push_str("</tr>");
        } else {
            close(&mut out, &mut open);
            if let Some(name) = line.strip_prefix("## ") {
                let id = name.to_lowercase().replace(|c: char| !c.is_ascii_alphanumeric(), "-");
                out.push_str(&format!(r#"<h2 id="{id}">{}</h2>"#, esc(name)));
                sections.push((id, esc(name)));
            } else if !line.is_empty() && !line.starts_with("# ") {
                out.push_str(&format!("<p>{}</p>", inline(line)));
            }
        }
    }
    close(&mut out, &mut open);
    (out, sections)
}

fn start(out: &mut String, open: &mut &'static str, tag: &'static str) {
    if *open != tag {
        close(out, open);
        out.push_str(&format!("<{tag}>"));
        *open = tag;
    }
}

fn close(out: &mut String, open: &mut &'static str) {
    if !open.is_empty() {
        out.push_str(&format!("</{open}>"));
        *open = "";
    }
}
