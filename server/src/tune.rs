//! Ringtones for his guitar: the ones that come with the Hub, and what the stick will take.

/// (name, text). All older than copyright, but the last, which is ours.
pub const PACK: [(&str, &str); 15] = [
    ("Korobeiniki", include_str!("../../tunes/korobeiniki.rtttl")),
    ("Mountain King", include_str!("../../tunes/mountain-king.rtttl")),
    ("Scarborough Fair", include_str!("../../tunes/scarborough-fair.rtttl")),
    ("Turkish March", include_str!("../../tunes/turkish-march.rtttl")),
    ("Canon", include_str!("../../tunes/canon.rtttl")),
    ("Twinkle", include_str!("../../tunes/twinkle.rtttl")),
    ("Fur Elise", include_str!("../../tunes/fur-elise.rtttl")),
    ("Fifth", include_str!("../../tunes/fifth.rtttl")),
    ("Night Music", include_str!("../../tunes/night-music.rtttl")),
    ("William Tell", include_str!("../../tunes/william-tell.rtttl")),
    ("Can-can", include_str!("../../tunes/can-can.rtttl")),
    ("Toccata", include_str!("../../tunes/toccata.rtttl")),
    ("Entertainer", include_str!("../../tunes/entertainer.rtttl")),
    ("Jingle Bells", include_str!("../../tunes/jingle-bells.rtttl")),
    ("Neon Pip", include_str!("../../tunes/neon-pip.rtttl")),
];

/// The text as one line, if the stick can play it. The rules are those of `core/song.cpp`.
pub fn clean(text: &str) -> Option<String> {
    let text = text.trim().replace(['\r', '\n', '\t'], " ");
    let (name, rest) = text.split_once(':')?;
    let text = format!("{name}:{}", rest.replace(' ', "")); // what is checked is what is sent
    (playable(&text)?).then_some(text)
}

fn playable(text: &str) -> Option<bool> {
    // 511 is the room on the stick
    if text.len() > 511 || !text.bytes().all(|b| (32..127).contains(&b)) {
        return None;
    }
    let low = text.to_ascii_lowercase();
    let mut parts = low.splitn(3, ':');
    let (_name, head, notes) = (parts.next()?, parts.next()?, parts.next()?);
    let length = |d: u32| matches!(d, 1 | 2 | 4 | 8 | 16 | 32);
    let octave = |o: u32| (3..=8).contains(&o);
    let (mut len, mut oct, mut bpm) = (4, 6, 63);
    for set in head.split_terminator(',') {
        let (k, v) = set.split_once('=')?;
        let v: u32 = v.parse().ok()?;
        match k {
            "d" if length(v) => len = v,
            "o" if octave(v) => oct = v,
            "b" if (25..=900).contains(&v) => bpm = v,
            _ => return None,
        }
    }
    let (mut count, mut total, mut sounds) = (0, 0.0_f32, false);
    for note in notes.split_terminator(',') {
        let mut rest = note;
        let number = |rest: &mut &str| {
            let n = rest.len() - rest.trim_start_matches(|c: char| c.is_ascii_digit()).len();
            let (digits, after) = rest.split_at(n);
            *rest = after;
            (n > 0).then(|| digits.parse().unwrap_or(9999))
        };
        let eat = |rest: &mut &str, c: char| rest.strip_prefix(c).map(|after| *rest = after).is_some();
        let d: u32 = number(&mut rest).unwrap_or(len);
        let c = rest.chars().next()?;
        if !length(d) || !"abcdefghp".contains(c) {
            return None;
        }
        rest = &rest[1..];
        eat(&mut rest, '#');
        let mut dot = eat(&mut rest, '.');
        let o = number(&mut rest).unwrap_or(oct);
        dot |= eat(&mut rest, '.');
        if !octave(o) || !rest.is_empty() {
            return None;
        }
        count += 1;
        total += (240000.0 / bpm as f32 / d as f32 * if dot { 1.5 } else { 1.0 }).min(60000.0);
        sounds |= c != 'p';
    }
    Some(sounds && count <= 160 && (1000.0..=90000.0).contains(&total))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn takes_what_the_stick_takes() {
        for (name, text) in PACK {
            assert!(clean(text).is_some_and(|t| t.starts_with(name)), "{name}");
        }
        for good in ["x:d=4,o=5,b=120:a4,8p,c#.,d.6,2h", " X : D=8, O=4 , B=60 :\r\n C , E,G, C5\n"] {
            assert!(clean(good).is_some(), "{good}");
        }
        let many = format!("x:d=32,b=400:a{}", ",a".repeat(159));
        assert!(clean(&many).is_some());
        let long = format!("x{}:c,d,e,f,g", "y".repeat(520));
        for bad in ["", "hello", "x:c", "x:d=3:c,d,e,f", "x:b=1:c", "x::i,d,e,f", "x::c9,d,e,f", "x::p,p,p,p", "é::c,d,e,f", &format!("{many},a"), &long] {
            assert!(clean(bad).is_none(), "{bad}");
        }
    }
}
