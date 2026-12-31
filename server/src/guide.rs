//! Beside his pages: what is in his menus. Only what he has, so what is to come stays a surprise.

use crate::html::esc;
use axum::http::header;
use axum::response::IntoResponse;
use serde_json::Value;

/// The pictures, drawn by the stick's own code (`sim/run.sh`), in the order of `draw::guide_sheet`.
pub async fn sheet() -> impl IntoResponse {
    ([(header::CONTENT_TYPE, "image/png")], include_bytes!("guide.png").as_slice())
}

const ACROSS: usize = 10;
const ITEMS_AT: usize = 3; // after the three tools
const ROW_AT: usize = 17; // after the fourteen things: the bottom button, as `Go` counts it

/// Each tool, and what is in it.
type Entry = (&'static str, &'static str);
const TOOLS: [(Entry, &[Entry]); 3] = [
    (("Food", "Feed him. He has his tastes."), &[
        ("Apple", "Crisp, and thrown if you like."),
        ("Fish", "From the sea."),
        ("Bread", "Plain and warm."),
        ("Cake", "Something sweet."),
        ("Carrot", "Crunchy."),
        ("Cheese", "With holes."),
    ]),
    (("Hand", "Touch him."), &[
        ("Pat", "A gentle hand on the head."),
        ("Tickle", "A feather."),
        ("Brush", "A tidy coat."),
        ("Hug", "Both arms round him."),
    ]),
    (("Play", "Play together."), &[
        ("Ball", "Throw it, he fetches."),
        ("Bubbles", "They float, he chases."),
        ("Balloon", "Up it goes."),
        ("Drum", "Loud and happy."),
    ]),
];

/// The bottom button, in the order of `Go` in `core/game.h`, from 1.
const TOGETHER: [Entry; 24] = [
    ("House", "Go in, or come out."),
    ("Boat", "He sails off and brings something back."),
    ("Dance", "A few steps, and boredom goes."),
    ("Fishing", "To the pond. Three pulls land a fish."),
    ("School", "One lesson a day, with a sum on the board."),
    ("Party", "Friends come to eat."),
    ("Date", "An evening with the one he likes."),
    ("Paint", "He paints a picture."),
    ("Garden", "He looks after what grows."),
    ("Kite", "Out in the wind."),
    ("Guitar", "A real tune, yours too if you give him one."),
    ("Stars", "Looking up, after dark."),
    ("Fly", "Tilt the stick to fly."),
    ("Trip", "To a city far away, and a postcard."),
    ("Rocket", "Off to space."),
    ("Album", "The pictures you have of him."),
    ("Holiday", "Days away in the Alps, Sardinia or Italy."),
    ("Shop", "Spend shells on hats and clothes."),
    ("Wardrobe", "Put on or take off what he owns."),
    ("Village", "Café, bakery, stalls and classmates."),
    ("Play", "Three one-minute games: Catch, Hop, Runner."),
    ("Ride", "Skateboard, bicycle, scooter, motorbike or jeep."),
    ("Visit", "Drop by a friend's house."),
    ("Outing", "24 daily & fun activities: bus, museum, snowboard, pool party & more."),
];

/// Before a stick has said what he has: what every pet starts with.
const BASICS: u64 = 1 << 1 | 1 << 2 | 1 << 3 | 1 << 4 | 1 << 6;

fn line(cell: usize, (name, what): Entry) -> String {
    format!(
        r#"<li><i class="pic" style="--x:{};--y:{}" aria-hidden="true"></i><div><b>{}</b><small>{}</small></div></li>"#,
        cell % ACROSS,
        cell / ACROSS,
        esc(name),
        esc(what),
    )
}

/// `state` is the last thing his stick said; `album` is whether there is a picture of him.
pub fn aside(state: Option<&Value>, album: bool) -> String {
    let has = state.and_then(|s| s["has"].as_u64()).unwrap_or(BASICS) | u64::from(album) << 16;
    let mut out = String::from(
        r#"<aside class="guide card"><details class="guide-box" open><summary class="guide-summary"><h3>Menus</h3><span class="badge">Guide</span></summary><div class="guide-body"><small>Side picks a tool, front opens it. Arrow goes back.</small>"#,
    );
    let mut cell = ITEMS_AT;
    for (t, (tool, things)) in TOOLS.into_iter().enumerate() {
        out.push_str(&format!(r#"<section><ul class="tool">{}</ul><ul>"#, line(t, tool)));
        for thing in things {
            out.push_str(&line(cell, *thing));
            cell += 1;
        }
        out.push_str("</ul></section>");
    }
    out.push_str("<section><h4>Together</h4><small>Bottom button shows these, front does one.</small><ul>");
    for (i, entry) in TOGETHER.into_iter().enumerate() {
        if has >> (i + 1) & 1 == 1 {
            out.push_str(&line(ROW_AT + i, entry));
        }
    }
    out.push_str(r#"</ul></section><small>More turns up as he grows.</small></div></details><script>if(innerWidth<=900)document.querySelector('.guide-box')?.removeAttribute('open');</script></aside>"#);
    out
}
