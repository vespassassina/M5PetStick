//! The numbers on the Life tab: what he feels and hides from the stick's screen,
//! a few counts, and two weeks of graphs.

use crate::app::App;
use crate::html::esc;
use crate::store::{now, Home, News, Pet, Picture, Res, Sample, FEELINGS};
use chrono::{Duration, NaiveDate};
use std::fmt::Write;

const DAYS: i64 = 14;
const NAMES: [&str; 6] = ["Hunger", "Tiredness", "Boredom", "Wants a cuddle", "Loneliness", "Love for you"];

pub fn section(app: &App, home: &Home, pet: &Pet, pictures: &[Picture]) -> Res<String> {
    let news: Vec<News> = home.history("", 100_000)?.into_iter().filter(|n| n.gen == pet.gen).collect();
    let today = app.local(now()).date_naive();
    let days: Vec<NaiveDate> = (0..DAYS).rev().map(|d| today - Duration::days(d)).collect();
    let samples = home.stats(pet.gen, now() - DAYS * 86400)?;

    let mut out = feelings(pet);

    let mut places: Vec<&str> = news.iter().map(|n| n.place.as_str()).filter(|p| !p.is_empty()).collect();
    places.sort_unstable();
    places.dedup();
    let tiles = [
        ("Days on the Hub", (now() - pet.first).max(0) / 86400 + 1),
        ("Moments this week", news.iter().filter(|n| n.at > now() - 7 * 86400).count() as i64),
        ("Pictures", pictures.iter().filter(|p| p.gen == pet.gen).count() as i64),
        ("Places seen", places.len() as i64),
    ];
    out.push_str(r#"<section class="kpis">"#);
    for (name, n) in tiles {
        write!(out, r#"<div class="card kpi"><b>{n}</b><small>{name}</small></div>"#)?;
    }
    out.push_str("</section>");

    if !samples.is_empty() {
        let daily = daily(app, &days, &samples);
        out.push_str(&lines("You and him", &days, &daily, &[4, 5]));
        out.push_str(&lines("What he needs", &days, &daily, &[0, 1, 2]));
    }

    let per_day: Vec<usize> = days.iter().map(|d| news.iter().filter(|n| app.local(n.at).date_naive() == *d).count()).collect();
    out.push_str(&bars(&days, &per_day));
    Ok(out)
}

/// The bars the stick keeps to itself. An older stick sends none.
fn feelings(pet: &Pet) -> String {
    let value = |k: &str| pet.state[k].as_i64().map(|v| v.clamp(0, 100));
    if value("bond").is_none() {
        return String::new();
    }
    let mood: String = pet.state["mood"].as_str().unwrap_or("fine").chars().take(12).collect();
    let mut chars = mood.chars();
    let mood = chars.next().map(|c| c.to_uppercase().collect::<String>() + chars.as_str()).unwrap_or_default();
    let mut out = format!(
        r#"<section class="card"><div class="row"><h3>How he is</h3><span class="badge badge-accent">{}</span></div><div class="meters">"#,
        esc(&mood)
    );
    // the two that are only seen here go first
    for i in [4, 5, 0, 1, 2, 3] {
        let v = value(FEELINGS[i]).unwrap_or(0);
        let _ = write!(out, r#"<span>{}</span><span class="meter"><i style="width:{v}%"></i></span><b>{v}</b>"#, NAMES[i]);
    }
    out + "</div></section>"
}

/// The average of each day, or nothing for a day he did not call home.
fn daily(app: &App, days: &[NaiveDate], samples: &[Sample]) -> Vec<Option<[i64; 6]>> {
    days.iter()
        .map(|d| {
            let of_day: Vec<&Sample> = samples.iter().filter(|s| app.local(s.at).date_naive() == *d).collect();
            let n = of_day.len() as i64;
            (n > 0).then(|| std::array::from_fn(|i| (of_day.iter().map(|s| s.v[i]).sum::<i64>() + n / 2) / n))
        })
        .collect()
}

fn lines(title: &str, days: &[NaiveDate], daily: &[Option<[i64; 6]>], which: &[usize]) -> String {
    let x = |d: usize| d as i64 * 20 + 10;
    let mut svg = String::new();
    let mut legend = String::new();
    for (colour, &i) in which.iter().enumerate() {
        let c = colour + 1;
        // a gap stays a gap: one line for each run of days
        let mut run = String::new();
        let mut last = None;
        for (d, day) in daily.iter().enumerate() {
            match day {
                Some(v) => {
                    let _ = write!(run, "{},{} ", x(d), 100 - v[i]);
                    last = Some((d, v[i]));
                }
                None if !run.is_empty() => {
                    let _ = write!(svg, r#"<polyline class="s{c}" points="{}"/>"#, run.trim_end());
                    run.clear();
                }
                None => {}
            }
        }
        if !run.is_empty() {
            let _ = write!(svg, r#"<polyline class="s{c}" points="{}"/>"#, run.trim_end());
        }
        if let Some((d, v)) = last {
            let _ = write!(svg, r#"<path class="dot s{c}" d="M{} {}h0"/>"#, x(d), 100 - v);
            let _ = write!(legend, r#"<span><i class="s{c}"></i>{} <b>{v}</b></span>"#, NAMES[i]);
        }
    }

    let mut table = String::from("<table><tr><th>Day</th>");
    for &i in which {
        let _ = write!(table, "<th>{}</th>", NAMES[i]);
    }
    table.push_str("</tr>");
    for (d, day) in daily.iter().enumerate() {
        let Some(v) = day else { continue };
        let words: Vec<String> = which.iter().map(|&i| format!("{} {}", NAMES[i], v[i])).collect();
        let _ = write!(svg, r#"<rect class="hit" x="{}" y="0" width="20" height="100"><title>{}: {}</title></rect>"#, x(d) - 10, days[d], words.join(", "));
        let _ = write!(table, "<tr><td>{}</td>", days[d]);
        for &i in which {
            let _ = write!(table, "<td>{}</td>", v[i]);
        }
        table.push_str("</tr>");
    }
    table.push_str("</table>");

    chart(title, &legend, days, 100, &svg, &table)
}

fn bars(days: &[NaiveDate], counts: &[usize]) -> String {
    let top = counts.iter().copied().max().unwrap_or(0).max(4);
    let mut svg = String::new();
    let mut table = String::from("<table><tr><th>Day</th><th>Moments</th></tr>");
    for (d, &n) in counts.iter().enumerate() {
        let h = n * 100 / top;
        let _ = write!(
            svg,
            r#"<rect class="bar" x="{}" y="{}" width="16" height="{h}"/><rect class="hit" x="{}" y="0" width="20" height="100"><title>{}: {n}</title></rect>"#,
            d * 20 + 2,
            100 - h,
            d * 20,
            days[d],
        );
        let _ = write!(table, "<tr><td>{}</td><td>{n}</td></tr>", days[d]);
    }
    table.push_str("</table>");
    if counts.iter().all(|&n| n == 0) {
        return r#"<section class="card chart"><h3>What happened</h3><small>Nothing in the last two weeks.</small></section>"#.into();
    }
    chart("What happened", "", days, top, &svg, &table)
}

fn chart(title: &str, legend: &str, days: &[NaiveDate], top: usize, svg: &str, table: &str) -> String {
    let short = |d: Option<&NaiveDate>| d.map_or(String::new(), |d| d.format("%m-%d").to_string());
    format!(
        r#"<section class="card chart"><div class="row"><h3>{title}</h3><small>Last {DAYS} days</small></div>
<div class="legend">{legend}</div>
<div class="plot"><div class="scale"><span>{top}</span><span>{}</span><span>0</span></div>
<svg viewBox="0 0 {} 100" preserveAspectRatio="none" role="img" aria-label="{title}"><path class="grid" d="M0 0H280M0 50H280M0 100H280"/>{svg}</svg>
<div class="span"><span>{}</span><span>{}</span></div></div>
<details><summary>Numbers</summary>{table}</details></section>"#,
        top / 2,
        DAYS * 20,
        short(days.first()),
        short(days.last()),
    )
}
