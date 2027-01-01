//! His tree, drawn. Every word here comes from the stick's own catalogue: what he is
//! sent as numbers, and nothing typed by anyone can reach the page.

use crate::app::{App, HomeRow};
use crate::html::{esc, icon};
use crate::pages::{answer, gathered, missing, pet_page, profile, shown};
use crate::store::{Night, Pet, Picture};
use axum::extract::{Path, Query, State};
use axum::response::{Html, Response};
use chrono::NaiveDate;
use std::collections::HashMap;
use std::sync::OnceLock;

/// The most a stick can send: 64 twigs of eight letters.
pub const MOST: usize = 64 * 8;

const LIMBS: [(&str, &str); 5] = [("TEMPER", "Temper"), ("SKILL", "Skills"), ("HOBBY", "Hobbies"), ("TASTE", "Tastes"), ("MIND", "Mind")];
const TEMPERS: usize = 5;

struct Thing {
    name: &'static str,
    /// Another thing, or a limb.
    parent: Result<usize, usize>,
    why: &'static str,
}

/// The same file the stick is built from.
fn catalogue() -> &'static [Thing] {
    static ALL: OnceLock<Vec<Thing>> = OnceLock::new();
    ALL.get_or_init(|| {
        let file = include_str!("../../core/twigs.def");
        let mut whys = HashMap::new();
        let mut ids: HashMap<&str, usize> = HashMap::new();
        let mut all = Vec::new();
        for line in file.lines() {
            if let Some(w) = line.strip_prefix("W(").and_then(|l| l.split_once(", \"")) {
                whys.insert(w.0, w.1.trim_end_matches("\")"));
            } else if let Some((id, rest)) = line.strip_prefix("T(").and_then(|l| l.split_once(", \"")) {
                let Some((name, rest)) = rest.split_once("\", ") else { continue };
                let Some((parent, feed)) = rest.trim_end_matches(')').split_once(", ") else { continue };
                let parent = LIMBS.iter().position(|l| l.0 == parent).map_or_else(|| Ok(ids.get(parent).copied().unwrap_or(0)), Err);
                ids.insert(id, all.len());
                all.push(Thing { name, parent, why: whys.get(feed).copied().unwrap_or("") });
            }
        }
        all
    })
}

struct Twig {
    thing: usize,
    strength: i32,
    from: u32,
    /// The day of his life it showed.
    day: i64,
}

impl Twig {
    fn name(&self) -> &'static str {
        let name = catalogue()[self.thing].name;
        // His temper has two sides: the sign says which.
        match name.split_once('|') {
            Some((a, b)) => if self.strength < 0 { b } else { a },
            None => name,
        }
    }

    fn why(&self) -> &'static str {
        match self.from {
            _ if self.thing < TEMPERS => catalogue()[self.thing].why,
            0 => "born that way",
            2 => "from before the tree",
            _ => catalogue()[self.thing].why,
        }
    }

    /// Temper is neither liked nor disliked.
    fn kind(&self) -> &'static str {
        if self.thing < TEMPERS { "leaf" } else if self.strength < 0 { "thorn" } else { "flower" }
    }
}

fn read(data: &str) -> Vec<Twig> {
    let mut out: Vec<Twig> = Vec::new();
    for part in data.as_bytes().chunks_exact(8) {
        let Some(v) = std::str::from_utf8(part).ok().and_then(|p| u32::from_str_radix(p, 16).ok()) else { continue };
        let thing = (v >> 24) as usize;
        if thing >= catalogue().len() || out.iter().any(|t| t.thing == thing) {
            continue;
        }
        let strength = i32::from((v >> 16) as u8 as i8).clamp(-100, 100);
        out.push(Twig { thing, strength, from: v >> 14 & 3, day: i64::from(v & 0x3fff) });
    }
    out.sort_by_key(|t| t.thing);
    out
}

/// What it hangs on: the nearest of its parents that is there, or its limb.
fn hangs_on(twigs: &[Twig], thing: usize) -> Result<usize, usize> {
    let mut p = catalogue()[thing].parent;
    loop {
        match p {
            Ok(i) => match twigs.iter().position(|t| t.thing == i) {
                Some(at) => return Ok(at),
                None => p = catalogue()[i].parent,
            },
            Err(limb) => return Err(limb),
        }
    }
}

const WIDE: f32 = 600.0;
const HIGH: f32 = 360.0;
/// Neighbouring limbs stop at different heights, so their names stay apart.
const LIMB: [f32; 5] = [70.0, 100.0, 62.0, 100.0, 70.0];
const FOOT: (f32, f32) = (300.0, 300.0);
const OUT: [f32; 5] = [70.0, 130.0, 190.0, 236.0, 268.0];

struct Drawing<'a> {
    twigs: &'a [Twig],
    /// What grows on each limb (the last five) and on each twig.
    on: Vec<Vec<usize>>,
    /// Links and names for the big one; a small one has titles only.
    big: bool,
    wood: String,
    ends: String,
    /// The highest it reaches, so the page leaves no empty sky.
    top: f32,
}

impl Drawing<'_> {
    fn leaves(&self, node: usize) -> usize {
        self.on[node].iter().map(|&i| self.leaves(i)).sum::<usize>().max(1)
    }

    /// `from`..`to` is the slice of sky it may use, in degrees from the right.
    fn grow(&mut self, node: usize, at: (f32, f32), depth: usize, from: f32, to: f32) {
        let mut lo = from;
        let total = self.leaves(node) as f32;
        for (k, i) in self.on[node].clone().into_iter().enumerate() {
            let span = (to - from) * self.leaves(i) as f32 / total;
            let turn = (lo + span / 2.0).to_radians();
            // every other one a little further, so neighbours do not sit on each other
            let r = OUT[depth.min(4)] - if k % 2 == 1 { 18.0 } else { 0.0 };
            let end = (FOOT.0 + r * turn.cos(), FOOT.1 - r * turn.sin());
            self.top = self.top.min(end.1);
            let t = &self.twigs[i];
            let thick = 1.5 + t.strength.abs() as f32 * 0.06;
            self.wood.push_str(&format!(
                r#"<path class="wood" d="M{:.0} {:.0}L{:.0} {:.0}" stroke-width="{thick:.1}"/>"#,
                at.0, at.1, end.0, end.1
            ));
            let (name, kind) = (t.name(), t.kind());
            let mark = match kind {
                "flower" => (0..5)
                    .map(|p| {
                        let a = (p as f32 * 72.0).to_radians();
                        format!(r#"<circle cx="{:.1}" cy="{:.1}" r="3.5"/>"#, end.0 + 4.0 * a.cos(), end.1 + 4.0 * a.sin())
                    })
                    .collect::<String>()
                    + &format!(r#"<circle class="heart" cx="{:.1}" cy="{:.1}" r="2"/>"#, end.0, end.1),
                "thorn" => format!(
                    r#"<path d="M{x:.1} {a:.1}l2 5 5 2-5 2-2 5-2-5-5-2 5-2z"/>"#,
                    x = end.0,
                    a = end.1 - 9.0
                ),
                _ => format!(r#"<ellipse cx="{:.1}" cy="{:.1}" rx="7" ry="4.5"/>"#, end.0, end.1),
            };
            let tip = format!(r#"<g class="{kind}"><title>{name}</title><circle class="touch" cx="{:.0}" cy="{:.0}" r="11"/>{mark}</g>"#, end.0, end.1);
            if self.big {
                self.ends.push_str(&format!(r##"<a href="#t{}" aria-label="{name}">{tip}</a>"##, t.thing));
            } else {
                self.ends.push_str(&tip);
            }
            self.grow(i, end, depth + 1, lo, lo + span);
            lo += span;
        }
    }
}

fn svg(twigs: &[Twig], big: bool) -> String {
    let n = twigs.len();
    let mut on = vec![Vec::new(); n + LIMBS.len()];
    for (i, t) in twigs.iter().enumerate() {
        match hangs_on(twigs, t.thing) {
            Ok(p) => on[p].push(i),
            Err(limb) => on[n + limb].push(i),
        }
    }
    let mut d = Drawing { twigs, on, big, wood: String::new(), ends: String::new(), top: FOOT.1 - 110.0 };
    // a bare limb still gets room for its name
    let room = |d: &Drawing, limb: usize| d.leaves(n + limb).max(3);
    let all: usize = (0..LIMBS.len()).map(|l| room(&d, l)).sum();
    let mut lo = 8.0;
    let mut names = String::new();
    // Temper on the left, Mind on the right.
    for limb in (0..LIMBS.len()).rev() {
        let span = 164.0 * room(&d, limb) as f32 / all as f32;
        let turn = (lo + span / 2.0).to_radians();
        let end = (FOOT.0 + LIMB[limb] * turn.cos(), FOOT.1 - LIMB[limb] * turn.sin());
        let thick = d.on[n + limb].iter().map(|&i| twigs[i].strength.abs()).max().unwrap_or(0) as f32 * 0.06 + 3.0;
        d.wood.push_str(&format!(
            r#"<path class="wood" d="M{} {}L{:.0} {:.0}" stroke-width="{thick:.1}"/><circle class="bud" cx="{:.0}" cy="{:.0}" r="4"/>"#,
            FOOT.0, FOOT.1, end.0, end.1, end.0, end.1
        ));
        if big {
            names.push_str(&format!(r#"<text x="{:.0}" y="{:.0}">{}</text>"#, end.0, end.1 + 16.0, LIMBS[limb].1));
        }
        d.grow(n + limb, end, 1, lo, lo + span);
        lo += span;
    }
    let top = (d.top - 20.0).max(0.0);
    let high = HIGH - top;
    format!(
        r#"<svg class="tree" viewBox="0 {top:.0} {WIDE} {high:.0}" role="img" aria-label="Tree"><path class="wood" d="M{x} 344V{y}" stroke-width="12"/><ellipse class="seed" cx="{x}" cy="346" rx="10" ry="7"/>{}{names}{}</svg>"#,
        d.wood,
        d.ends,
        x = FOOT.0,
        y = FOOT.1,
    )
}

/// What a touched twig says.
fn notes(app: &App, slug: &str, night: &Night, twigs: &[Twig], pictures: &[Picture]) -> String {
    let today = NaiveDate::parse_from_str(&night.day, "%Y-%m-%d").ok();
    twigs
        .iter()
        .map(|t| {
            // the calendar day it showed, counted back from the night of this tree
            let date = today.and_then(|d| d.checked_sub_days(chrono::Days::new((night.n - t.day).max(0) as u64)));
            let picture = pictures.iter().find(|p| Some(app.local(p.at).date_naive()) == date).map_or(String::new(), |p| {
                format!(r#"<a href="/p/{slug}/show#p{0}"><img class="picture" src="/p/{slug}/pic/{0}.png" alt="" loading="lazy"></a>"#, p.id)
            });
            format!(
                r#"<article class="card twig-note" id="t{}"><h3 class="row"><span class="{}">●</span>{}</h3><small>Day {}{}</small><p>{}</p>{picture}</article>"#,
                t.thing,
                t.kind(),
                t.name(),
                t.day,
                date.map_or(String::new(), |d| format!(" · {d}")),
                t.why(),
            )
        })
        .collect()
}

const SLIDE: &str = r#"<script>
const f=document.querySelector('.slide');if(f){const b=f.querySelector('button');if(b)b.hidden=true;if(f.d)f.d.onchange=()=>f.submit()}
</script>"#;

pub async fn page(State(app): State<App>, Path(slug): Path<String>, Query(q): Query<HashMap<String, String>>) -> Response {
    let Some(h) = shown(&app, &slug) else { return missing() };
    let out = draw(&app, &h, &slug, q.get("pet").and_then(|v| v.parse().ok()), q.get("d").and_then(|v| v.parse().ok()));
    answer(&h, out)
}

fn draw(app: &App, h: &HomeRow, slug: &str, pet: Option<i64>, d: Option<usize>) -> crate::store::Res<Html<String>> {
    let home = app.home(h.id)?;
    let (pets, pictures, name) = gathered(&home, slug)?;
    let now_gen = pets.first().map_or(0, |p| p.gen);
    let who: Option<&Pet> = pet.and_then(|g| pets.iter().find(|p| p.gen == g)).or(pets.first());
    let gen = who.map_or(0, |p| p.gen);
    let of = |gen: i64| pictures.iter().filter(|p| p.gen == gen).cloned().collect::<Vec<_>>();
    let mut body = profile(app, h, pets.first(), &name, &of(now_gen), "/tree");
    let nights = home.trees(gen)?;
    let whose = if gen == now_gen { String::new() } else { format!("<h3>{}</h3>", esc(who.map_or("", |p| &p.name))) };
    if nights.is_empty() {
        body.push_str(&format!(r#"<div class="card nothing" title="No tree yet">{}</div>"#, icon("tree")));
    } else {
        // From his first night to today, or to his last: a day with no change has no night of its own.
        let date = |s: &str| NaiveDate::parse_from_str(s, "%Y-%m-%d").unwrap_or_default();
        let first = date(&nights[0].day);
        let end = if gen == now_gen { app.local(crate::store::now()).date_naive() } else { date(&nights[nights.len() - 1].day) };
        let span = (end - first).num_days().max(date(&nights[nights.len() - 1].day).signed_duration_since(first).num_days()) as usize;
        let at = d.unwrap_or(span).min(span);
        let day = first + chrono::Days::new(at as u64);
        let night = nights.iter().rev().find(|n| date(&n.day) <= day).unwrap_or(&nights[0]);
        let twigs = read(&night.data);
        body.push_str(&format!(r#"<section class="grown">{whose}{}"#, svg(&twigs, true)));
        if span > 0 {
            let pet = if gen == now_gen { String::new() } else { format!(r#"<input type="hidden" name="pet" value="{gen}">"#) };
            body.push_str(&format!(
                r#"<form class="slide row" method="get">{pet}<small>{first}</small><input type="range" name="d" min="0" max="{span}" value="{at}" aria-label="Day"><small>{day}</small><button class="btn btn-ghost" title="Show" aria-label="Show">{}</button></form>"#,
                icon("next")
            ));
        } else {
            body.push_str(&format!(r#"<small class="slide">{day}</small>"#));
        }
        body.push_str(&notes(app, slug, night, &twigs, &of(gen)));
        body.push_str("</section>");
    }
    // The others, side by side.
    let mut others = String::new();
    for p in pets.iter().filter(|p| p.gen != gen) {
        let Some(last) = home.trees(p.gen)?.pop() else { continue };
        others.push_str(&format!(
            r#"<a class="card tree-past" href="/p/{slug}/tree?pet={}">{}<h4>{}</h4></a>"#,
            p.gen,
            svg(&read(&last.data), false),
            esc(&p.name)
        ));
    }
    if !others.is_empty() {
        body.push_str(&format!(r#"<div class="cards">{others}</div>"#));
    }
    body.push_str(SLIDE);
    Ok(pet_page(app, h, pets.first(), &name, &of(now_gen), &body))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn the_catalogue_is_the_sticks() {
        let all = catalogue();
        assert_eq!(all.len(), include_str!("../../core/twigs.def").lines().filter(|l| l.starts_with("T(")).count());
        for (i, t) in all.iter().enumerate() {
            assert!(!t.name.is_empty() && !t.name.contains(['<', '&', '"']), "{i}");
            assert!(!t.why.is_empty() || t.parent.is_err() || all[i..].iter().any(|c| c.parent == Ok(i)), "{} says nothing", t.name);
            if let Ok(p) = t.parent {
                assert!(p < i, "{} comes before its parent", t.name);
            }
        }
    }
}
