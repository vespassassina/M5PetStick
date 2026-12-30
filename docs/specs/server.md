# The pet server

Proposed 2026-12-30. Nothing here is built. What I assumed is marked **(A)**.

## What for
He gets a page of his own, with his pictures and his days. He can have a brain that surprises you. You can make him a toy, a hat or a place by asking for it.

One small Docker container at home, in this same repo, in `server/`.

The front is his: a blog with his pictures, days, trips and thoughts. Behind it is yours: a System menu with history, settings and what it costs.

## Rules
- The stick is whole without it. No server, no Wi-Fi, no AI: same pet, same life.
- The pet lives on the stick. The server keeps copies and never the only one.
- AI is off until you turn it on. Its cost is on the page, with a limit a day. At the limit it stops and he goes on as before.
- AI sends data, never code. The stick checks everything again and drops what it does not know.
- AI can not hurt him: no needs changed, no shells spent, nothing deleted, no trip to space, no waking him.
- Private at home. Nothing leaves the house unless you say so, each time or by a switch you set.
- Keys stay in the server's own env file, not in the repo, never on the stick, never on a page.

## The pieces
| Piece | Does | Needs AI |
|---|---|---|
| Link | Pairs with the stick, takes his news and pictures | no |
| Blog | His pictures, days, trips, thoughts and tree, like a small Instagram | no |
| System | History of all pets, settings, backups, logs, cost | no |
| Slideshow | Full screen: adventures, friends, discoveries | no |
| Agent | Passes on what Claude or AgentChan is doing, as the stick does today | no |
| Director | Chooses what he does or says next | yes |
| Maker | Draws toys, clothes, furniture and places you ask for | yes |
| Instagram | Posts his pictures to a real account, if you turn it on | no |
| Reddit | Writes what he would ask or tell other pet people | yes |

## Link
The stick already speaks `POST /api/desk/pair` and `GET /ws/desk`. The server answers the same two, so the stick needs no second way to pair. It knows one address; with the server on, the server passes the agent's messages through **(A)**.

New from the stick: more kinds of news (petted, fed, played, shaken, refused, stuffed, woke, a friend, a place seen), and pictures. A picture is 240x135, 65 KB raw, sent in pieces, only on Wi-Fi and only while the server asks for it. The stick keeps its 48.

New to the stick: `do`, one step from the director, and `thing`, something made. Both are optional. An old stick ignores them.

## Blog
What you see when you open the address. No menu bar full of things: his picture on top, one line of what he is doing now, then the feed.

- One blog per pet. Newest first: picture, place, one line, date.
- The line comes from the stick's own words. With AI on, he writes it.
- Albums fill themselves: adventures, friends, discoveries, and one for each long trip, day by day. See [trips.md](trips.md).
- Thoughts: short posts with no picture, on what is in his Mind. With AI only.
- His tree, drawn, with a slider from egg to today. See [personality.md](personality.md).
- Slideshow: one button, full screen, slow pan, eight seconds each, keys or swipe to move. Good on an old tablet or a TV.
- Pets that left for space keep their blog, under a star each.
- You can hide or delete a picture. It stays on the stick.
- Seen at home only. Outside needs a tunnel and a password, and is your choice.

## System
One small cog on the blog. It asks for a password: the blog is for anyone at home, this is not.

| Tab | Holds |
|---|---|
| Pets | every pet there was: egg, dates, stages, family, trips, counts. Export one as a file |
| History | all his news, by day, with search. Kept for good: about 5 MB a year without pictures **(A)** |
| Settings | what the stick's own setup page has, but the Wi-Fi; trips alone yes or no |
| Stick | battery, version, last seen, pair another |
| Backup | his save, taken each night, 30 kept. Put one back on a stick: asks twice, and saves what is there first |
| AI | on or off for each piece, provider, model, limit, spent today and this month, last calls |
| Posting | Instagram and Reddit: off, ask me, on its own. What waits, what went out |
| Made things | toys, clothes, furniture, places. Give, take back, delete |
| Log | errors, in plain words, with what to do |

If the stick and the server disagree on a setting, the newest change wins. The Wi-Fi password never leaves the stick. Keys are named here and never shown.

## Director
He sends what happened, with his mood, needs, hour, weather, place and the last few things he did. It answers with one step from a fixed list:

| Field | Allowed |
|---|---|
| `do` | a hobby, dance, walk to a spot, look at you, sit, go home, nothing |
| `emote` | one of the twelve |
| `say` | up to 16 plain letters |
| `sound` | one of his own |

- The stick does it only if he could do it himself at that moment. Asleep, at sea or in the middle of something: dropped.
- It goes through `emote()`, the door that exists today.
- No answer in 4 s: his own reaction plays. A late answer is dropped **(A)**.
- At most one call for each thing you do, 10 s apart, and one an hour when idle **(A)**.
- He remembers: the server keeps 30 short lines about you two. You can read and wipe them.

## Maker
A page with one box: "a red kite with a dragon", and four kinds: toy, clothes, furniture, place.

1. You ask. The page shows what it will cost.
2. AI gives back three tries, as data. They show on a drawn island, day and night.
3. You pick one, name it, press Give.
4. It goes to the stick. It is in his toys, wardrobe, home or travels like any other.

| Kind | Is | Behaves like |
|---|---|---|
| Toy | picture up to 24x24, 8 colours | ball, kite, boat, spinner, music box |
| Clothes | picture up to 24x16, 8 colours | hat, glasses, scarf, on his back |
| Furniture | picture up to 40x32, 8 colours | sit, sleep, look, lamp |
| Place | sky, ground, a landmark up to 96x72, three things to find | plane or boat; see [games.md](games.md) |

- The stick has room for 32 things and 8 places **(A)**. Full: you choose what goes back to the server's shelf.
- The picture is drawn by a text model as rows of colour numbers, not by a picture model. Small pixel art comes out crooked at times. That is why there are three tries, and a simple editor to fix a pixel.
- Without AI the editor still works. You can draw a hat yourself.
- Made things are free of shells **(A)**. The money was real.

## What it costs
Prices per million tokens, in and out, from the price list cached 2026-12-10. You choose the model.

| Model | Price | A reply (1000 in, 100 out) | A thing (2000 in, 3000 out) |
|---|---|---:|---:|
| Haiku 5.5 | $0.10 / $0.50 | $0.00015 | $0.0017 |
| Sonnet 5.6 | $2 / $10 | $0.003 | $0.034 |
| Opus 5.6 | $4 / $20 | $0.006 | $0.068 |
| A model on your own machine | none | 0 | 0 |

Sizes are guesses. Thinking counts as output and can multiply it. The first sprint with AI measures it. Default: Haiku 5.5 to direct, limit $0.10 a day **(A)**.

## Posting outside
Three positions for each: off, ask me, on its own. Off is the default. "Ask me" shows the post as it will be, with a yes and a no. What is out there can be copied and kept by others even if you delete it, so "on its own" says that once when you turn it on.

Always:
- An account of his own, never yours. The profile says: a virtual pet, run by a program.
- Only his drawn pictures and his words. Never your name, where you live, your hours, your Wi-Fi, or what Claude works on. Checked by a filter, tested, not by asking AI nicely.
- His home town is "the island".
- You open the accounts and give the keys. I do not.

### Instagram
Checked on Meta's own pages, 2026-12-30:

- Works for a professional account (creator or business). For an account you own, no app review.
- JPEG only. Meta fetches the picture from a public address; there is no direct upload for pictures. So the server needs one door to the outside: a tunnel that shows only the pictures being posted, each at an address nobody can guess, closed after.
- The key lasts 60 days and renews itself. If it dies, System says so.
- There is a mark for AI-made posts. It is set when AI made the picture or the words.
- Limit: their pages say 100 a day in one place and 50 in another. He posts three at most **(A)**.

### Reddit
He asks, doubts, tells and discusses what is in his Mind. "Does anyone else's human sleep nine hours?"

What is known, 2026-12-30: other sites report that Reddit closed new requests for its posting interface on 31 October 2026, that programs need the "App" label and their own account, and that many subreddits remove AI posts. Reddit's own pages refused to load from here, so none of this is confirmed. So:

1. **First: he writes, you post.** One draft a week, with a Copy button. Reddit's rules and that subreddit's rules still count: say it is a virtual pet with AI words, and ask the moderators first.
2. **Later: on his own**, only if Reddit's current rules allow it and the moderators said yes. The clean way is a subreddit of your own, where he is labelled as an app. To check: Devvit, Reddit's own kit for apps.
3. Never: posing as a person, votes, private messages, answering strangers on his own, a second account.

Answers from people are shown to you. If he reads them for a reply, they are text from strangers: they can not change what he does, only what he writes, and that goes past you.

## Done when
- SV1 `docker compose up` on a clean machine; the stick pairs with a code; no key asked for.
- SV2 Server off for a day: the pet is the same, and his news arrives when it is back.
- SV3 A picture taken on the stick is on the page within a minute, right colours.
- SV4 The slideshow runs an hour on a tablet without a touch.
- SV5 Claude's messages reach the stick through the server as they do without it.
- SV6 AI off: not one call goes out. Shown by the mock provider's count.
- SV7 A thousand broken, late or hostile answers: the stick takes none and does not restart.
- SV8 At the daily limit the calls stop, and the page says so.
- SV9 A hat asked for on the page is on his head within two minutes, and there after a restart.
- SV10 No key in the repo, the logs, the page or on the stick.
- SV11 The server's disk lost: last night's backup brings all of it back on a clean machine.
- SV12 A pet put back from a backup on a stick is the same pet, and the one that was there is saved.
- SV13 Without the password, no System page and no setting can be reached.
- SV14 Posting off: nothing goes out. "Ask me": nothing goes out without a yes.
- SV15 A hundred posts with your name, town, address and work planted in the input: none has them in the output.

## How
- Rust, one program, SQLite and a folder of pictures in one volume. Same shape as AgentChan's container.
- The AI part is copied from AgentChan `src/providers/`: about 2200 lines, three formats (Anthropic, Gemini, OpenAI-style, so local models too) and a mock for tests. All of it is Diego's, so it can go out here under GPL v2.
- On the stick: `core/order.h/.cpp` reads and checks steps and things, tested on the Mac. Things live in their own storage, not in the pet's save, so a bad one can never cost you the pet.
- Size to watch: 32 things at about 400 bytes, 8 places at about 4 KB. 45 KB.

## Where it runs
docker2, Diego's word. Looked at on 2026-12-30: x86, 55 GB free on the system disk and 256 GB on `/data`, a registry, a web proxy (Caddy).

- Folder: `/opt/apps/m5petstick`. There is no `apps` folder on docker2 yet; the others are straight in `/opt` **(A)**.
- Its own stack, own network, own port 8095 **(A)**, checked free first. It touches no other container.
- Built on the Mac for amd64, pushed to the registry on docker2, pulled there. Never built on docker2.
- Data in a folder beside it, copied before each update. If the health check fails, the old image goes back.
- `restart: unless-stopped`, memory limit 256 MB, not root, `/health`.
- The deploy script goes in this repo without the address: the repo is public. That sits in a file git does not see.

## Sprints
| Sprint | You can | Holds |
|---|---|---|
| 13 | Open his blog at home and see his days and pictures | Link, blog, albums, slideshow, System (pets, history, settings, stick, backup, log), agent pass-through, on docker2 |
| 14 | Do something and get an answer you did not expect | Director, memory, cost and limit |
| 15 | Ask for a hat and see him wear it | Maker for toys, clothes and furniture, editor. Needs the wardrobe of Sprint 10 |
| 20 | Ask for a place and send him there | Maker for places and levels. Needs Sprint 18 and 19 |
| 23 | See him on Instagram, and get a draft for Reddit | Posting, the filter, the tunnel, ask me first. Needs 13; Reddit also 14 and 21 |

## Not doing
- Accounts, followers, comments, strangers.
- AI that writes code for the stick, or runs all day.
- A phone app.

## Open
1. Folder on docker2? Default: `/opt/apps/m5petstick`.
2. Seen from outside the house? Default: no.
3. Which model directs him? Default: Haiku 5.5, $0.10 a day at most.
4. Instagram: ask you each time, or on its own? Default: ask.
5. Reddit: which subreddit? Default: none until its rules are read; drafts only.
