//! One post a day, in his own words, from what the stick and the Hub saw. No AI.
//! Only kinds listed here are told: what people type to him never is.

use crate::store::News;

pub struct Entry {
    pub title: String,
    pub text: String,
}

/// What he says about a town or a wild place he came back from.
fn place(p: &str) -> Option<(&'static str, &'static str)> {
    Some(match p {
        "paris" => ("Paris", "The tower is much taller than me."),
        "rome" => ("Rome", "I counted columns and lost count."),
        "newyork" => ("New York", "Everything there is in a hurry. I was not."),
        "london" => ("London", "It rained, politely."),
        "tokyo" => ("Tokyo", "So many lights. I blinked a lot."),
        "cairo" => ("Cairo", "The pyramids are very pointy."),
        "rio" => ("Rio", "I danced, or something like it."),
        "sydney" => ("Sydney", "The roofs there look like sails."),
        "reef" => ("the reef", "A fish looked at me for a long time."),
        "volcano" => ("the volcano", "Warm feet all day."),
        "jungle" => ("the jungle", "Something up a tree laughed at me."),
        "ice" => ("the ice", "I slid further than I meant to."),
        "alps" => ("the Alps", "So much snow. My nose is still red."),
        "sardinia" => ("Sardinia", "Clear blue water and warm sand."),
        "italy" => ("Rome and Pisa", "Old stones, leaning towers and very good pizza."),
        _ => return None,
    })
}

/// The same day always reads the same; two days need not.
fn pick<'a>(day: i64, turn: i64, from: &[&'a str]) -> &'a str {
    from[(day + turn).rem_euclid(from.len() as i64) as usize]
}

fn times(n: usize, once: &str, twice: &str, more: &str) -> Option<String> {
    Some(match n {
        0 => return None,
        1 => once.into(),
        2 => twice.into(),
        _ => more.replace('#', &n.to_string()),
    })
}

/// His short emote words, as said, without the Hub's stand-ins.
fn quote(rows: &[&News], what: &str, plain: &str) -> Option<String> {
    let mut said: Vec<&str> = Vec::new();
    for n in rows.iter().filter(|n| n.what == what && !n.line.is_empty() && n.line != plain) {
        if !said.contains(&n.line.as_str()) {
            said.push(&n.line);
        }
    }
    let last = said.len().saturating_sub(2);
    (!said.is_empty()).then(|| said[last..].iter().map(|s| format!("\u{201c}{s}\u{201d}")).collect::<Vec<_>>().join(" and "))
}

/// `rows` are one day's news, oldest first. None when there is nothing of his to tell.
pub fn write(day: i64, rows: &[&News], pictures: usize) -> Option<Entry> {
    let count = |w: &str| rows.iter().filter(|n| n.what == w).count();
    let has = |w: &str| count(w) > 0;
    let mut told: Vec<String> = Vec::new();
    let mut title = "";
    // The biggest thing of the day names it, so these come in order of weight.
    let mut big = |yes: bool, name: &'static str, words: &str| {
        if yes {
            if title.is_empty() {
                title = name;
            }
            told.push(words.into());
        }
    };
    big(has("hatched"), "Hello, world", "I hatched today. Everything is very big.");
    big(has("space"), "Off to space", "I climbed into a little spaceship and waved goodbye.");
    big(has("wed"), "A wedding", "I got married. There was cake.");
    big(has("baby"), "A baby", "We have a baby. I keep going to look.");
    big(has("grew"), "I grew", "I grew a little. My bed feels smaller.");
    big(has("sailed"), "Setting off", "I set off on a trip with a very small bag.");
    big(has("party"), "Party", "There was a party and I stayed to the end.");

    let mut towns: Vec<(&str, &str)> = Vec::new();
    for p in rows.iter().filter(|n| n.what == "place").filter_map(|n| place(&n.place)) {
        if !towns.contains(&p) {
            towns.push(p);
        }
    }
    let mut trip = String::new();
    for (name, words) in &towns {
        told.push(format!("I am back from {name}. {words}"));
        if trip.is_empty() {
            trip = format!("Back from {name}");
        }
    }
    if towns.is_empty() && has("returned") {
        told.push("I came home. My own bed is the best one.".into());
    }
    if has("found") {
        told.push("I brought something back for the house.".into());
    }

    let mut friends: Vec<String> = Vec::new();
    for n in rows.iter().filter(|n| n.what == "friend") {
        let who = match n.line.strip_suffix(" came") {
            Some("the robot") => "The robot".to_string(),
            Some(name) if !name.is_empty() => name.to_string(),
            _ => "A friend".to_string(),
        };
        if !friends.contains(&who) {
            friends.push(who);
        }
    }
    for who in &friends {
        told.push(format!("{who} came to see me."));
    }

    told.extend(times(count("fed"), "I had something to eat.", "I ate twice.", "I ate # times. No regrets."));
    told.extend(quote(rows, "fed", "something to eat").map(|q| format!("My verdict: {q}.")));
    told.extend(times(count("played"), "We played.", "We played twice. I nearly won.", "We played # times. I am very good now."));
    told.extend(quote(rows, "played", "playtime").map(|q| format!("I shouted {q}.")));
    told.extend(times(count("petted"), "I got a cuddle.", "Two cuddles today.", "# cuddles today. I am counting."));
    told.extend(quote(rows, "petted", "a cuddle").map(|q| format!("I said {q}.")));
    if has("present") {
        told.push("Somebody left me a present.".into());
    }
    if has("stuffed") {
        told.push("I ate too much and had to lie down.".into());
    }
    if has("refused") {
        told.push("I said no to something. I have taste.".into());
    }
    if has("shaken") {
        told.push("Somebody shook my whole world. I am fine.".into());
    }
    if has("misses_you") {
        told.push("I looked for you and missed you.".into());
    }
    told.extend(times(pictures, "I took a photo.", "I took two photos.", "I took # photos."));
    if told.is_empty() && !has("woke") {
        return None;
    }

    let title = if !title.is_empty() {
        title.to_string()
    } else if !trip.is_empty() {
        trip
    } else if !friends.is_empty() {
        "Company".to_string()
    } else if told.len() > 3 {
        "A busy day".to_string()
    } else {
        pick(day, 0, &["An island day", "Small things", "A quiet one"]).to_string()
    };
    if has("woke") {
        told.insert(0, pick(day, 1, &["I woke up and said good morning to the sea.", "Good morning from the island.", "I woke up, stretched, and had a look outside."]).into());
    }
    told.push(pick(day, 2, &["That was my day.", "The sea says hello.", "I liked it here today.", "Tomorrow I might try fishing.", "I will tell the palm tree about it."]).into());
    Some(Entry { title, text: told.join(" ") })
}
