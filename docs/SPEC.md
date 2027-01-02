# Spec (2026-12-29, proposed)

Why and look: `DESIGN.md`. Sources: `RESEARCH.md`.

## Built (Sprint 1)
Three eggs, island three screens wide, day and night, feed, pet, shake, tilt, hunger, save, new egg, screen off after 60 s.

## Review of what is built
| # | Finding | How found |
|---|---|---|
| R1 | Tilt drags it around while asleep: 100 px in 5 s | simulated |
| R2 | Hunger only slows it. Starving, it walked 4444 px in 10 min | simulated |
| R3 | Same walk after every boot (fixed random seed) | simulated |
| R4 | Never full: ate 20 apples of 20 | simulated |
| R5 | Petting changes nothing | read |
| R6 | Saves every 60 s: feed, switch off, the meal can be lost | read |
| R7 | Screen off only cuts the light; the loop keeps running | read |
| R8 | No battery sign | read |
| R9 | The shake that wakes it also drops apples | read |
| R10 | Clock cannot be set on the stick; no summer time | read |

Not confirmed on the device: tilt direction, sound.

## Sprint 2: it's alive
- S2.1 Asleep, it does not move. Tilt has no effect. (R1)
- S2.2 Two boots give two different walks. (R3)
- S2.3 Four drives, 0 to 100: hunger, sleep, fun, affection. The strongest above 60 shows as a bubble and picks what it does. (R2)
- S2.4 Hunger below 20: a snack goes down, but two of them and he is stuffed (S4.12). Stuffed, he refuses the apple and shakes his head. (R4)
- S2.5 Petting lowers the affection drive. Asleep, it only smiles. (R5)
- S2.6 Tool row as in `DESIGN.md`. The ball: it fetches, fun is fed.
- S2.7 Picked up after 10 min or more: it turns and greets within 1 s of the screen lighting.
- S2.8 Every action is saved within 2 s. A version 1 save loads with species and hunger intact. (R6)
- S2.9 On battery the screen goes off after "Sleeps after" (30 s, 1 or 2 min; 1 min at first), sooner on a low battery; 20 s if it woke by itself. On USB it stays lit. Screen off means light sleep. Button or pick-up wakes it in under 1 s. A waking shake drops nothing. (R7, R9)
- S2.10 Below 15 % battery it yawns and a small battery shows. (R8)
- S2.11 Clock set on the stick with A and B; Central European summer time is automatic. (R10)
- S2.12 Away 48 h or more: drives stop rising, grass is long, it sulks 10 s, then runs to you.
- S2.13 With a town set, the clock, sunrise and sunset are that town's. Without one: Central European time, sun 7 to 19.
- S2.14 Rain, snow, fog, cloud and storm outside show on the island. Fetched at most every 30 min, only with the screen lit. Older than 3 h: clear sky.
- S2.15 Hold A 3 s: the stick opens its own Wi-Fi, shows a QR code, and serves a page for Wi-Fi, town, brightness, sleep and sound. The page says what went wrong: network, password or town. It closes itself after 10 min.
- S2.16 The page never gets the stored password back, and no log holds it. A failed change keeps the old network.

## Sprint 3: home and adventures
- S3.1 It goes in the house by itself and the camera follows. Bed, stove, sofa and fire each feed a want. Above 85 it helps itself, down to 45, less than you give.
- S3.2 Over a simulated day with no input, every want is met at least once and it uses at least three things.
- S3.1a It sleeps in its bed only. At bedtime it walks home first. A storm sends it home, rain keeps it in. On holiday too: asleep from 21:00 to 07:00.
- S3.1b Four homes, by age: 0, 1, 3 and 7 days. The first time it sees the new one, it shows you.
- S3.1c Eight mementos on the shelf: egg shell; 10 apples; 10 balls fetched; 20 pets; a storm; snow; 7 days; 30 days. Each found once, kept in the save.
- S3.1d A scarf from day 1, a cap from day 7, a nightcap in bed. It dreams of what it knows.
- S3.1e It speaks in sweeps: twelve meanings, one pitch per species, small talk never twice the same, joy, dancing and purring in several tunes. His own pitch, tree, island and timing come from five numbers drawn when the egg opens. Silent asleep, and with sound off in setup.
- S3.1f Version 1 and 2 saves load; the pet keeps its wants. Its age starts at the update.
- S3.2a The bottom button shows what you two do: house, boat, dance. It steps, A does it, 3 s later it leaves. Held a second, the screen goes off.
- S3.2b House: it goes in, or out. Dance: 5 s, cures boredom by 15. Tired it refuses both, asleep it only smiles, in a storm it stays in.
- S3.3 Boat: it walks to the jetty and sails. The first trip takes 10 min, the others 30 to 120 min of real time, also while off. At sea it wants nothing, and sleeps at night. Bottom button then A calls it home in 15 s, with nothing. While it asks where to go, the bottom button answers first.
- S3.4 One choice per trip: two places, top button or bottom button. No answer by the last quarter: it chooses.
- S3.5 It returns with a postcard and one of 12 finds, three from each of four places. None twice before all are found. No trip can fail or hurt it.
- S3.6 The find stands on the island for good, and a trip survives a power cut (save version 4; 1 to 3 load).
- S3.7 Steps shorten the trip, counted while the screen is on. To check by hand: within 15 % of 200 counted steps.

## Sprint 4: it grows
- S4.1 Baby, young after 1 day, grown after 7. Two grown forms per species. Trips plus a third of the fish: 7 or more makes an explorer (hat, satchel), else a homebody (woolly hat, jumper). Set once, with a party. No bad form.
- S4.2 Three traits: bold/shy, lively/lazy, curious/greedy. Seeded at hatching, up to half more or less likely. Pet him during an act or within 5 s: it becomes more likely, a fifth each time he does it, capped at double. Petting twice in one go teaches once. Acts: sofa, fire, shelf, stove, going out, dancing.
- S4.3 Three skills, cooking, fishing, sailing: a step at 5 and at 15 uses. You see it: better dishes, quicker bites, a better sail. Meals fill more, trips get shorter, by a tenth, then a quarter.
- S4.4 Five island levels, at 0, 2, 5, 8 and 12 finds: butterflies, lanterns, a swing, a lighthouse. Seasons and moon are the real ones, turned over south of the equator. Wind follows the weather and the date.
- S4.5 Fishing, the fourth thing on the bottom button. He walks to the pond and casts three times. The bobber dips and he fights the fish for 20 s: three pulls on the front button land it, none and it gets away. Four kinds, better ones as the island grows; the first of each hangs at home. Bottom or top button stops. Missed is just missed. Storm, night or a tired pet: no.
- S4.6 All of it survives a restart. A save from Sprint 3 loads and gets its traits then.
- S4.7 When all is well he puts on a small show every 25 to 50 s: waves at you, knocks on the glass, breathes on it, peeks, butterfly, sneeze. Never the same twice running. Any button ends it. Sliding hard into the edge makes him dizzy.
- S4.8 Pictures. Hold B 0.6 to 3 s and let go: a picture of the moment, without menus. He takes his own after 6 minutes together, then every 2 hours, and of a first fish and a city. 48 are kept. Full, his oldest goes; yours are never replaced by his.
- S4.9 The album is on the bottom button: A older, B newer, C closes. The setup page shows the same pictures and saves one as a PNG with its date.
- S4.10 A touch brings the picture close to him, twice as big, within half a second. 8 s without one and the island is back. Close while he eats, cooks, reads, paints, gardens or plays guitar. Wide for fishing, the ball, the kite, a slide, a party and the bottom menu.
- S4.11 With the guitar he plays a real tune: one of three free ones, or yours. Yours is ringtone text (RTTTL), 1 to 90 s, at most 511 characters: pasted on the setup page, or sent from the Hub. It is kept on the stick. The setup page sends it nowhere.
- S4.14 On the Hub, a pet's Settings tab sends a tune: one from the pack in `tunes/` (old melodies and one of our own), your own text or file, or "forget yours". It waits until the stick says it has it.
- S4.12 Thrown food and the ball make him drop what he does and run to them, 70 px/s. Asleep, the apple waits for the morning. Two snacks without hunger: stuffed for 30 s, with a belly and a burp; he refuses food and is slow with the ball. Not saved, no harm done.
- S4.13 A touch, food, the ball, a shake, a bump, a lost fish and your return each get an emote: a small picture, up to 16 letters, or both, about 3 s. Never the same twice running for one cause. With the sunglasses he stops and faces you; not while his hands are busy. Asleep he shows none.

## Sprint 5: AgentChan and StackChan
- S5.1 The setup page (S2.15) also takes the brain's address and the desk code. Nothing is compiled in. The code is used once; a new address forgets the token, an empty one forgets the brain.
- S5.2 It joins as a desk: `POST /api/desk/pair`, then `GET /ws/desk`. Built and tested in AgentChan (D-226).
- S5.3 A message from the brain arrives as mail within 2 s while connected. An envelope shows until it is read: top button opens it, any button turns the page, the last closes it. Plain letters, 511 at most, then "...". Four wait at most; the oldest goes first. They survive a restart.
- S5.4 Six moments go to the brain: hatched, grew, sailed, returned, found, misses you. Nothing else leaves the stick. They go over the desk's own line as `{"type":"event","event":"pet_grew","data":{"ago":13}}`, one of each kind waiting at most, lost when the stick is switched off.
- S5.4a "Misses you": untouched for 24 h, on USB, awake and at home. Once per absence.
- S5.5 StackChan visits: the message `/stackchan` invites it. The robot stands beside him for a minute, his company and fun get better. It waits until he is awake and free. The real one reacts through an event rule.
- S5.6 The brain may write the postcard text. One model call per trip at most, off by default, cost shown first. Built via Hub Brain (`director::postcard_text`) and `HubMsg::Card`.
- S5.7 Brain gone, wrong token, garbage or a 1 MB message: the pet plays on.
- S5.8 On USB it stays connected. On battery it connects when picked up, for 20 s at most.
- S5.9 On USB, mail, a visit or his return lights the screen for 20 s, as if picked up. Never at his bedtime, nor in the first hour of a nap.
- S5.10 Voice: a short A listens, A again or 5 s sends. The sound goes to the Hub, which gets the text from the endpoint set on its Speech page and matches English command words. Words that match none go to the brain if it is on and under its limit; it may pick only a command from the list (no StackChan) and a reply of 16 characters. The pet shows what was done or replied, or what was heard with a "?". Speech off or down: he says so. "guitar", "tune", "song", "sing" or "music" has him drop what he does and play (S4.11), heard however long ago a button was pressed; too small, stuffed or worn out, he says so.
- S5.11 Make by voice: words that start (after "can you", "please") with make, draw, build, knit, sew or craft, then "a", "an" or "some", are a wish, checked before the command words. He says "drawing...". The brain, if on and under its limit, draws it as clothes (16x12, worn on the head), a toy (16x16) or furniture (20x16) in the seven Maker colours; the Hub cleans the pixels and gives it like any made thing (SV9, 32 kept, oldest dropped). Without a usable drawing, the offline Maker shapes it for the nouns it has; otherwise "can't draw that".
- S5.11 The AI page lists the last 100 lines of each stick: what was heard and done, and each prompt and reply of the model, cut at 400 characters. Never sound or keys.
- S5.12 One shake, bump or disliked food does not make him cross: it takes several in a few minutes.

Known: the brain refuses a message while the stick is offline, it does not queue. AgentChan ignores event frames today; until it learns them, moments are sent and nothing reacts.

## Sprint 6: Claude
- S6.1 Pairs over Bluetooth with the Claude desktop app, using the protocol of `claude-desktop-buddy` (needs the app's developer mode).
- S6.2 Idle, working, waiting for you and done each show as something the pet does.
- S6.3 Answers permission requests (S6.11). It can do nothing else to Claude.
- S6.4 Working: he sits still at a small laptop, when nothing else is on. His wants, his bed, an errand and your buttons come first. At sea it looks like idle.
- S6.5 Waiting for you: a sign with "!" beside him, and he asks once. Asleep the sign stands there and he is silent. It wins over the envelope beside a sleeper.
- S6.6 Done: a hop, a happy sound and a tick for 8 s. Idle: a small spark floats near him.
- S6.7 The pairing code covers the screen, lights it, and stops the game until it is typed or given up.
- S6.8 Off by default, on the setup page. Bluetooth runs only on USB. Nothing heard for 30 s: Claude is gone, he plays on.
- S6.9 Claude waiting lights a dark screen once per wait. Never at his bedtime, nor in the first hour of a nap.
- S6.10 Speaks the whole buddy protocol: state, message and log, tokens, time and owner's name; answers status, name, owner and unpair.
- S6.11 A request waiting: A opens it before anything else. A allows once, B denies, C goes back. Ignored for 0.5 s; back after 30 s; answered elsewhere, it closes. A cut hint says "...".
- S6.12 Else a short A listens; A again sends, B or holding cancels, 5 s ends it. B opens the tool row.
- S6.13 The Claude screen (bottom button menu, only while connected): what it sent to show, and what it is doing. Any button leaves. A shake makes it dizzy.
- S6.14 Takes a character pack dropped on the Claude app (1.8 MB, up to 32 GIFs, or words). It has its own flash and stays after a restart. No pack: a spark.
- S6.15 While connected a small spark stands top right, beside the server's mark.
- S6.16 How he is kept shows. A snack when not hungry fattens him, ball and walking train him, hunger thins him, left alone the muscle goes: chubby, slim, athletic. A baby does not change.
- S6.17 The Hub has the manual (`/manual`, from `docs/MANUAL.md`). His Life tab shows him at each age reached and in each shape; ages to come stay a surprise.
- S6.18 His town can be changed from his Settings on the Hub. The stick forgets the old place and looks the new one up at its next visit to the network; the Hub says if it was not found. Wi-Fi and the Hub address stay on the stick.

## Menus, tastes and quirks ([specs/habits.md](specs/habits.md))

- S7.1 A on a tool slides its row over the tools, on the thing used last; B walks it; A does it; the menu closes after 3 s.
- S7.2 Six foods, four ways to pet, four toys, each looks different on screen.
- S7.3 From the pet number, one loved and one disliked per row. A disliked food still feeds him. A disliked thing never takes anything away.
- S7.4 Petting or feeding him during an act or within 5 s teaches it, once: 20, loved 30, disliked 0. Hobbies learn too. A day without praise takes 2.
- S7.5 Two quirks from the pet number, the second from the Pupil stage, never Bouncy with Dawdler.
- S7.6 Shaking drops no food.
- S7.7 A save from before loads and keeps what he learnt.
- S7.8 The row starts with an arrow. B reaches it after the last thing; A on it slides back to the tools.
- S7.9 A bubble is never under the menu.
- S7.11 The bottom menu has two levels: Home, Play, Friends, Travel, Town, then their things. The bottom button moves, the front one goes in or does it, an arrow goes back. Left for 3 s it closes and does nothing. At sea or on a trip: only the house.
- S7.10 Beside his pages on the Hub: every menu and what each thing is. Of the bottom row, only what this pet has grown into.

## His website (`/p/<pet>/site`)

- S10.1 His own home page, shown to whoever may see his pages. He arranges it from his number and what he likes best: one of six layouts, eight themes, patterns, frames, stickers and a greeting. It stays the same between visits. Every tab of his pages links to it.
- S10.2 It holds what is his: about, pixel art, his shown photos, a film of him, his song, what he likes, his diary. A hidden photo never shows. More of it the older he is.
- S10.3 Pictures, film and song are made by the Hub. Nothing is loaded from outside.
- S10.4 For who asks for less motion nothing moves until they press Play, and no sound plays unasked.
- S10.5 Only the owner can have him redecorate (his Settings, General).
- S10.6 The page counts its visits.

## Later, each needs its own yes
- It hears you: blow and clap, screen lit only, sound never stored or sent.
- Visits between two sticks. Needs a second stick.

The family moved to [specs/life.md](specs/life.md), Sprints 7 to 9.

## Security
Wi-Fi password, and from Sprint 5 the token, live in the stick's flash, never in git or logs. The flash is not encrypted: who holds the stick can read them. The link to the brain is plain HTTP on the home network, like the robot's. The desk token opens nothing else and can be revoked.

Bluetooth is encrypted and needs the 6-digit code shown on the stick. The app sends more than we use, message previews included: only the counts are read, the rest is dropped at once, never stored, shown or logged. The stick never approves anything.

## Not doing
Death, meters, shop, currency, menus of mini-games, accounts, voice chat on the stick. StackChan talks better.
