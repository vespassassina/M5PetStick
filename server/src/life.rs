//! Life tab: scrollable lifeline bar + slideshow of a pet's important, fun, and best moments,
//! with optional AI life summary and AI-authored moments (respects Brain on/off & daily limits).

use crate::app::{App, HomeRow};
use crate::director;
use crate::html::{esc, icon};
use crate::pages::{answer, gathered, missing, pet_page, profile, shown};
use crate::store::{now, Home, News, Picture, Res};
use crate::system::{alert, Admin};
use axum::extract::{Form, Path, State};
use axum::response::{Html, Response};
use serde::{Deserialize, Serialize};
use std::collections::HashMap;

pub const MAX_AI_MOMENTS: usize = 32;

#[derive(Clone, Serialize, Deserialize)]
#[serde(default)]
pub struct Moment {
    pub at: i64,
    pub date: String,
    pub kind: String, // "milestone" | "adventure" | "fun" | "best" | "ai"
    pub title: String,
    pub text: String,
    pub pic_id: Option<i64>,
    pub ai: bool,
}

impl Default for Moment {
    fn default() -> Self {
        Self { at: 0, date: String::new(), kind: "fun".into(), title: String::new(), text: String::new(), pic_id: None, ai: false }
    }
}

fn classify_news(n: &News) -> Option<(&'static str, String, String)> {
    let line = n.line.trim();
    match n.what.as_str() {
        "hatched" => Some(("milestone", "Hatched!".into(), if line.is_empty() { "Stepped out of the egg and met the island.".into() } else { line.into() })),
        "grew" => Some(("milestone", "Grew up".into(), if line.is_empty() { "Reached a brand new stage of life.".into() } else { line.into() })),
        "wed" => Some(("best", "Wedding day".into(), if line.is_empty() { "Celebrated a wedding with friends and cake.".into() } else { line.into() })),
        "baby" => Some(("milestone", "A new egg!".into(), if line.is_empty() { "The family grew bigger today.".into() } else { line.into() })),
        "party" => Some(("fun", "Island party".into(), if line.is_empty() { "Balloons, cake, and friends dancing.".into() } else { line.into() })),
        "space" => Some(("milestone", "Sailed to the stars".into(), if line.is_empty() { "Boarded the ship and left a star in the sky.".into() } else { line.into() })),
        "place" | "sailed" | "returned" => Some(("adventure", "Adventure".into(), if line.is_empty() { "Set off to see somewhere new.".into() } else { line.into() })),
        "found" => Some(("best", "Treasure found".into(), if line.is_empty() { "Found a keepsake to bring back home.".into() } else { line.into() })),
        "friend" => Some(("fun", "A friend visited".into(), if line.is_empty() { "Spent good time hanging out with a friend.".into() } else { line.into() })),
        "played" | "petted" if !line.is_empty() => Some(("fun", "Fun moment".into(), line.into())),
        _ => None,
    }
}

pub fn ai_moments(home: &Home) -> Res<Vec<Moment>> {
    Ok(home.get("life_ai_moments")?.and_then(|s| serde_json::from_str(&s).ok()).unwrap_or_default())
}

pub fn save_ai_moment(home: &Home, mut m: Moment) -> Res<()> {
    let mut list = ai_moments(home)?;
    m.ai = true;
    list.push(m);
    if list.len() > MAX_AI_MOMENTS {
        list.drain(0..list.len() - MAX_AI_MOMENTS);
    }
    home.set("life_ai_moments", Some(&serde_json::to_string(&list)?))
}

pub fn summary(home: &Home) -> Res<Option<String>> {
    home.get("life_summary")
}

pub fn save_summary(home: &Home, text: &str) -> Res<()> {
    home.set("life_summary", Some(text))
}

/// Build the full chronological lifeline: real milestones, photo memories, and AI-added moments.
pub fn build(app: &App, home: &Home, pictures: &[Picture]) -> Res<Vec<Moment>> {
    let mut out = Vec::new();
    let news = home.history("", 200)?;

    // Track which pictures get attached to a news moment on the same day
    let mut used_pics = std::collections::HashSet::new();

    for n in news.iter().rev() {
        let Some((kind, title, text)) = classify_news(n) else { continue };
        let date = app.local(n.at).format("%Y-%m-%d").to_string();
        let pic = pictures.iter().find(|p| !used_pics.contains(&p.id) && (p.at - n.at).abs() <= 43_200);
        let pic_id = pic.map(|p| {
            used_pics.insert(p.id);
            p.id
        });
        out.push(Moment { at: n.at, date, kind: kind.into(), title, text, pic_id, ai: false });
    }

    // Add remaining visible photos as standalone visual memories
    for p in pictures.iter().rev() {
        if used_pics.contains(&p.id) {
            continue;
        }
        let date = app.local(p.at).format("%Y-%m-%d").to_string();
        let text = if p.line.trim().is_empty() { if p.album.is_empty() { "A snapshot.".to_string() } else { format!("A snapshot from {}.", p.album) } } else { p.line.clone() };
        let kind = if p.album == "adventures" { "adventure" } else if p.album == "discoveries" { "best" } else { "fun" };
        out.push(Moment { at: p.at, date, kind: kind.into(), title: "Snapshot".into(), text, pic_id: Some(p.id), ai: false });
    }

    // Add AI-authored moments
    for m in ai_moments(home)? {
        out.push(m);
    }

    out.sort_by_key(|m| m.at);
    Ok(out)
}

fn render_life(app: &App, h: &HomeRow, above: &str) -> Res<Html<String>> {
    let home = app.home(h.id)?;
    let (pets, pictures, name) = gathered(&home, &h.slug)?;
    let moments = build(app, &home, &pictures)?;
    let bio = summary(&home)?;
    let ai_cfg = director::load(app).unwrap_or_default();
    let slug = &h.slug;

    let mut body = profile(app, h, pets.first(), &name, &pictures, "/life");
    if !above.is_empty() {
        body.push_str(above);
    }

    if let Some(p) = pets.first() {
        body.push_str(&crate::guide::growing_up(&p.state));
        body.push_str(&crate::metrics::section(app, &home, p, &pictures)?);
    }

    // AI Life Summary card
    if let Some(ref s) = bio {
        body.push_str(&format!(
            r#"<section class="card life-summary"><div class="row"><span class="badge badge-accent">AI Story</span><small>Life so far</small></div><p>{}</p></section>"#,
            esc(s),
        ));
    }

    if moments.is_empty() {
        body.push_str(r#"<section class="card nothing"><p>No life moments yet. Play, travel, or take a picture to start his lifeline.</p></section>"#);
    } else {
        let mut nodes = String::new();
        let mut data_json = Vec::with_capacity(moments.len());
        for (i, m) in moments.iter().enumerate() {
            let pic_url = m.pic_id.map(|id| format!("/p/{slug}/pic/{id}.png")).unwrap_or_default();
            let thumb = if !pic_url.is_empty() {
                format!(r#"<img src="{pic_url}" alt="" loading="lazy">"#)
            } else {
                format!(r#"<span class="life-dot-icon">{}</span>"#, icon("star"))
            };
            let active = if i == moments.len() - 1 { " is-active" } else { "" };
            nodes.push_str(&format!(
                r#"<button type="button" class="life-node{active}" data-idx="{i}" data-kind="{}"><span class="life-thumb">{thumb}</span><span class="life-pin"></span><small>{}</small></button>"#,
                esc(&m.kind),
                esc(&m.date),
            ));
            data_json.push(serde_json::json!({
                "date": m.date,
                "kind": m.kind,
                "title": m.title,
                "text": m.text,
                "pic": pic_url,
                "ai": m.ai,
            }));
        }
        let last = moments.len() - 1;
        let json_str = serde_json::to_string(&data_json)?.replace("</", "<\\/");

        body.push_str(&format!(
            r#"<section class="card life-stage" aria-live="polite">
  <div class="life-media bezel" id="life-media"></div>
  <div class="life-copy">
    <div class="row"><span class="badge" id="life-date"></span><span class="badge badge-accent" id="life-kind"></span><span class="life-count" id="life-count"></span></div>
    <h3 id="life-title"></h3>
    <p id="life-text"></p>
  </div>
  <div class="life-controls">
    <button type="button" class="btn btn-ghost" id="life-prev" aria-label="Previous">{}</button>
    <button type="button" class="btn btn-primary" id="life-play" aria-label="Play slideshow">{}<span>Play</span></button>
    <button type="button" class="btn btn-ghost" id="life-next" aria-label="Next">{}</button>
  </div>
</section>
<section class="card lifeline-wrap">
  <div class="lifeline-bar" id="lifeline-bar" role="listbox" aria-label="Scrollable lifeline"><div class="lifeline-track"></div>{nodes}</div>
  <input type="range" class="lifeline-range" id="lifeline-range" min="0" max="{last}" value="{last}" aria-label="Scrub through his life">
</section>
<script>
(()=>{{
  const M={json_str};
  if(!M.length)return;
  let i=M.length-1,timer=0,x0=null;
  const media=document.getElementById('life-media'),date=document.getElementById('life-date'),
        kind=document.getElementById('life-kind'),cnt=document.getElementById('life-count'),
        title=document.getElementById('life-title'),text=document.getElementById('life-text'),
        bar=document.getElementById('lifeline-bar'),rng=document.getElementById('lifeline-range'),
        playBtn=document.getElementById('life-play'),nodes=[...bar.querySelectorAll('.life-node')];
  function show(idx,scrollBar){{
    i=Math.max(0,Math.min(M.length-1,idx));
    const m=M[i];
    date.textContent=m.date;
    kind.textContent=m.ai?'AI · '+m.kind:m.kind;
    cnt.textContent=(i+1)+' / '+M.length;
    title.textContent=m.title;
    text.textContent=m.text;
    media.innerHTML=m.pic?'<img class="picture" src="'+m.pic+'" alt="">':'<div class="picture life-emblem"><span>★</span></div>';
    rng.value=String(i);
    nodes.forEach((n,k)=>n.classList.toggle('is-active',k===i));
    if(scrollBar&&nodes[i])nodes[i].scrollIntoView({{behavior:'smooth',inline:'center',block:'nearest'}});
  }}
  nodes.forEach((n,k)=>n.addEventListener('click',()=>show(k,true)));
  rng.addEventListener('input',()=>show(Number(rng.value),true));
  let st=0;
  bar.addEventListener('scroll',()=>{{
    clearTimeout(st);
    st=setTimeout(()=>{{
      const mid=bar.scrollLeft+bar.clientWidth/2;
      let best=i,dist=1e9;
      nodes.forEach((n,k)=>{{const d=Math.abs((n.offsetLeft+n.offsetWidth/2)-mid);if(d<dist){{dist=d;best=k;}}}});
      if(best!==i)show(best,false);
    }},80);
  }},{{passive:true}});
  document.getElementById('life-prev').addEventListener('click',()=>show(i-1,true));
  document.getElementById('life-next').addEventListener('click',()=>show(i+1,true));
  playBtn.addEventListener('click',()=>{{
    if(timer){{clearInterval(timer);timer=0;playBtn.querySelector('span').textContent='Play';}}
    else{{playBtn.querySelector('span').textContent='Pause';timer=setInterval(()=>show((i+1)%M.length,true),4500);}}
  }});
  const stage=document.querySelector('.life-stage');
  stage.addEventListener('touchstart',e=>x0=e.touches[0].clientX,{{passive:true}});
  stage.addEventListener('touchend',e=>{{if(x0===null)return;const dx=e.changedTouches[0].clientX-x0;x0=null;if(Math.abs(dx)>40)show(dx<0?i+1:i-1,true);}},{{passive:true}});
  document.addEventListener('keydown',e=>{{if(e.key==='ArrowLeft')show(i-1,true);else if(e.key==='ArrowRight')show(i+1,true);}});
  show(i,true);
}})();
</script>"#,
            icon("back"),
            icon("play"),
            icon("next"),
        ));
    }

    // AI Storyteller controls + link to his own published mini-website
    body.push_str(&format!(
        r#"<section class="card"><div class="row"><h3>Made on his PC</h3><a class="btn btn-ghost" href="/p/{slug}/site">Visit his website →</a></div><small>A retro pixel homepage he built and published himself.</small></section>"#
    ));
    if ai_cfg.enabled {
        body.push_str(&format!(
            r#"<section class="card life-ai"><div class="row"><h3>AI Storyteller</h3><span class="badge badge-success">Brain On</span></div>
<div class="row">
  <form method="post" action="/p/{slug}/life/ai"><input type="hidden" name="do" value="summarize"><button class="btn btn-primary" type="submit">Summarize his life</button></form>
  <form method="post" action="/p/{slug}/life/ai"><input type="hidden" name="do" value="add"><button class="btn btn-ghost" type="submit">Add a moment</button></form>
</div></section>"#
        ));
    } else {
        body.push_str(
            r#"<section class="card life-ai"><div class="row"><h3>AI Storyteller</h3><span class="badge">Brain Off</span></div><small>Turn on Brain in <a href="/system/ai">Settings → AI &amp; voice</a> to summarize his life or add AI moments.</small></section>"#,
        );
    }

    Ok(pet_page(app, h, pets.first(), &name, &pictures, &body))
}

pub async fn page(State(app): State<App>, Path(slug): Path<String>) -> Response {
    let Some(h) = shown(&app, &slug) else { return missing() };
    answer(&h, render_life(&app, &h, ""))
}

/// Retro pixel-art mini-website built and "published" by the pet on his PC (`/p/{slug}/site`).
pub async fn site(State(app): State<App>, Path(slug): Path<String>) -> Response {
    let Some(h) = shown(&app, &slug) else { return missing() };
    let out = (|| -> Res<Html<String>> {
        let home = app.home(h.id)?;
        let (pets, pictures, name) = gathered(&home, &h.slug)?;
        let bio = summary(&home)?.unwrap_or_else(|| format!("Hi! I am {name}. I made this website on my PC between adventures!"));
        let hits: u64 = home.get("site_hits")?.and_then(|s| s.parse().ok()).unwrap_or(0) + 1;
        let _ = home.set("site_hits", Some(&hits.to_string()));
        // Deterministic 12x8 pixel-art masterpiece drawn by the pet on his PC
        let mut seed: u32 = (h.id as u32).wrapping_mul(2654435761) ^ 0x5A17;
        let pal = ["#1c2238", "#ffd447", "#e06a3b", "#4fae4a", "#7ec8f2", "#ff6fa8", "#ffffff"];
        let mut rects = String::new();
        for y in 0..8 {
            for x in 0..6 {
                seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
                let col = pal[((seed >> 24) as usize) % pal.len()];
                rects.push_str(&format!(r#"<rect x="{x}" y="{y}" width="1" height="1" fill="{col}"/><rect x="{}" y="{y}" width="1" height="1" fill="{col}"/>"#, 11 - x));
            }
        }
        let art = format!(r#"<svg viewBox="0 0 12 8" style="width:180px;height:120px;border-radius:10px;border:3px solid var(--gold);image-rendering:pixelated" shape-rendering="crispEdges">{rects}</svg>"#);
        let body = format!(
            r#"<section class="card" style="text-align:center;display:grid;gap:var(--space-4);justify-items:center">
  <span class="badge badge-accent">★ Made by {} on his PC ★</span>
  <h2>Welcome to {}'s Home Page!</h2>
  <p style="max-width:48ch">{}</p>
  <div><h4>My Latest PC Pixel Art</h4>{art}</div>
  <div class="row"><span class="badge">Visitor #{hits:06}</span><a class="btn btn-primary" href="/p/{slug}/life">← Back to Life</a></div>
</section>"#,
            esc(&name),
            esc(&name),
            esc(&bio),
        );
        Ok(pet_page(&app, &h, pets.first(), &format!("{name}'s Site"), &pictures, &body))
    })();
    answer(&h, out)
}

pub async fn ai_act(_: Admin, State(app): State<App>, Path(slug): Path<String>, Form(f): Form<HashMap<String, String>>) -> Response {
    let Some(h) = shown(&app, &slug) else { return missing() };
    let action = f.get("do").map(String::as_str).unwrap_or("");
    let res: Res<String> = async {
        let home = app.home(h.id)?;
        let (_pets, pictures, name) = gathered(&home, &h.slug)?;
        let moments = build(&app, &home, &pictures)?;
        let digest: String = moments
            .iter()
            .rev()
            .take(12)
            .map(|m| format!("{}: {} ({})", m.date, m.title, m.text))
            .collect::<Vec<_>>()
            .join("; ");
        match action {
            "summarize" => match director::life_summarize(&app, h.id, &name, &digest).await? {
                Some(text) => {
                    save_summary(&home, &text)?;
                    Ok(alert("success", "Life summary updated by AI."))
                }
                None => Ok(alert("warning", "Brain is off or at its daily limit.")),
            },
            "add" => match director::life_add_moment(&app, h.id, &name, &digest).await? {
                Some((title, text)) => {
                    let at = now();
                    let date = app.local(at).format("%Y-%m-%d").to_string();
                    let pic_id = pictures.first().map(|p| p.id);
                    save_ai_moment(&home, Moment { at, date, kind: "ai".into(), title, text, pic_id, ai: true })?;
                    Ok(alert("success", "AI added a new moment to his lifeline."))
                }
                None => Ok(alert("warning", "Brain is off or at its daily limit.")),
            },
            _ => Err("unknown life action".into()),
        }
    }
    .await;
    let above = res.unwrap_or_else(|e| alert("danger", &e.to_string()));
    answer(&h, render_life(&app, &h, &above))
}
