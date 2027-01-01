//! Beside his pages: what is in his menus. Only what he has, so what is to come stays a surprise.

use crate::html::esc;
use axum::http::header;
use axum::response::IntoResponse;
use serde_json::Value;

/// The pictures, drawn by the stick's own code (`sim/run.sh`), in the order of `draw::guide_sheet`.
pub async fn sheet() -> impl IntoResponse {
    ([(header::CONTENT_TYPE, "image/png")], include_bytes!("guide.png").as_slice())
}

/// Him, for each of the 32 looks: six ages, then the four shapes. Drawn by `sim/run.sh` too.
pub async fn growth_sheet() -> impl IntoResponse {
    ([(header::CONTENT_TYPE, "image/png")], include_bytes!("growth.png").as_slice())
}

const AGES: [&str; 6] = ["baby", "toddler", "pupil", "teen", "grown", "elder"]; // as `STAGES` in `core/hub.cpp`
const SHAPES: [&str; 4] = ["plain", "chubby", "slim", "athletic"]; // as `Build`

/// How he has grown. The ages to come and the other shapes are not drawn: they stay a surprise.
pub(crate) fn growing_up(state: &Value) -> String {
    let (Some(kin), Some(stage)) = (state["kin"].as_u64(), state["stage"].as_str()) else { return String::new() };
    let Some(age) = AGES.iter().position(|&a| a == stage) else { return String::new() };
    let kin = kin.min(31);
    let cell = |column: usize, name: &str, now: bool| {
        let here = if now { r#" aria-current="true""# } else { "" };
        format!(r#"<li{here}><i class="grow" style="--x:{column};--y:{kin}" aria-hidden="true"></i><small>{name}</small></li>"#)
    };
    let mut out = String::from(r#"<section class="card growth"><h3>Growing up</h3><ul>"#);
    for (i, name) in AGES.iter().enumerate() {
        match i <= age {
            true => out.push_str(&cell(i, name, i == age)),
            false => out.push_str(r#"<li class="unknown"><i class="grow" aria-hidden="true">?</i><small>?</small></li>"#),
        }
    }
    out.push_str("</ul>");
    if age > 0 {
        // A baby does not change shape.
        let build = state["build"].as_str().unwrap_or("plain");
        // His shape now, and no other: they come from how he lives.
        if let Some(i) = SHAPES.iter().position(|&s| s == build) {
            out.push_str(&format!("<h3>Shape</h3><ul>{}</ul>", cell(AGES.len() + i, build, true)));
        }
    }
    out + "</section>"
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
const TOGETHER: [Entry; 25] = [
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
    ("Claude", "While the Claude app is connected: your character and what Claude is doing."),
];

/// The bottom button's two levels, as `GROUPED` in `core/life.cpp`: places in `TOGETHER`.
const GROUPS: [(&str, &[usize]); 5] = [
    ("Home", &[0, 8, 18, 15]),
    ("Play", &[20, 2, 10, 9, 7, 21, 3, 11]),
    ("Friends", &[5, 6, 22, 19, 24]),
    ("Travel", &[1, 12, 13, 14, 16]),
    ("Town", &[4, 17, 23]),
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
/// Opens the guide; it floats over the page and costs it no room.
pub fn button() -> String {
    format!(r#"<button class="btn btn-ghost icon-btn" type="button" popovertarget="guide" title="His menus" aria-label="His menus">{}</button>"#, crate::html::icon("help"))
}

pub fn aside(state: Option<&Value>, album: bool) -> String {
    let has = state.and_then(|s| s["has"].as_u64()).unwrap_or(BASICS) | u64::from(album) << 16 | 1 << 25;  // Claude: whenever it is connected
    let mut out = String::from(
        r#"<aside class="guide card" id="guide" popover><div class="row sys-head"><h3>Menus</h3><button class="btn btn-ghost" type="button" popovertarget="guide" popovertargetaction="hide">Close</button></div><div class="guide-body"><small>Side picks a tool, front opens it. Arrow goes back.</small>"#,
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
    out.push_str("<section><h4>Together</h4><small>Bottom button picks a group, front opens it. Then the same for a thing.</small>");
    for (group, things) in GROUPS {
        let here: String = things.iter().filter(|&&i| has >> (i + 1) & 1 == 1).map(|&i| line(ROW_AT + i, TOGETHER[i])).collect();
        if !here.is_empty() {
            out.push_str(&format!("<h5>{group}</h5><ul>{here}</ul>"));
        }
    }
    out.push_str(r#"</section><small>More turns up as he grows.</small></div></aside>"#);
    out
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn everything_is_in_one_group() {
        let mut all: Vec<usize> = GROUPS.iter().flat_map(|g| g.1.iter().copied()).collect();
        all.sort();
        assert_eq!(all, (0..TOGETHER.len()).collect::<Vec<_>>());
    }
}
