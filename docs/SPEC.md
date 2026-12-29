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
- S2.4 Hunger below 20: it refuses the apple and shakes its head. (R4)
- S2.5 Petting lowers the affection drive. Asleep, it only smiles. (R5)
- S2.6 Tool row as in `DESIGN.md`. The ball: it fetches, fun is fed.
- S2.7 Picked up after 10 min or more: it turns and greets within 1 s of the screen lighting.
- S2.8 Every action is saved within 2 s. A version 1 save loads with species and hunger intact. (R6)
- S2.9 Screen off means light sleep. Button or pick-up wakes it in under 1 s. A waking shake drops nothing. (R7, R9)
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
- S3.1a It sleeps in its bed only. At bedtime it walks home first. A storm sends it home, rain keeps it in.
- S3.1b Four homes, by age: 0, 1, 3 and 7 days. The first time it sees the new one, it shows you.
- S3.1c Eight mementos on the shelf: egg shell; 10 apples; 10 balls fetched; 20 pets; a storm; snow; 7 days; 30 days. Each found once, kept in the save.
- S3.1d A scarf from day 1, a cap from day 7, a nightcap in bed. It dreams of what it knows.
- S3.1e It speaks in sweeps: twelve meanings, one pitch per species, small talk never twice the same. Silent asleep, and with sound off in setup.
- S3.1f Version 1 and 2 saves load; the pet keeps its wants. Its age starts at the update.
- S3.3 It asks to sail (bubble with a boat). A says go. Trip: 30 min to 8 h of real time, also while off.
- S3.4 One or two choices per trip, left or right. No answer in 2 h: it chooses, by character.
- S3.5 It returns with a postcard and one of 24 finds, no duplicate before half are found. No trip can fail or hurt it.
- S3.6 The find is placed on the island or in the house, and survives a power cut.
- S3.7 Steps shorten the trip, if the step probe passes: within 15 % of 200 counted steps, hand and pocket.

## Sprint 4: it grows
- S4.1 Baby, young after 1 day, grown after 7. Two grown forms per species, explorer and homebody. No bad form.
- S4.2 Three traits: bold/shy, lively/lazy, curious/greedy. Seeded at hatching. Petting within 5 s of an act makes that act more likely, capped at double.
- S4.3 Three skills, cooking, fishing, sailing: better with use, and you can see it.
- S4.4 Five island levels, from finds. Wind, seasons and moon follow the date.

## Sprint 5: AgentChan and StackChan
- S5.1 The setup page (S2.15) also takes the brain's address and the desk code. Nothing is compiled in.
- S5.2 It joins as a desk: `POST /api/desk/pair`, then `GET /ws/desk`. Built and tested in AgentChan (D-226).
- S5.3 A message from the brain arrives as mail within 2 s while connected.
- S5.4 Six moments go to the brain: hatched, grew, sailed, returned, found, misses you. Nothing else leaves the stick.
- S5.5 StackChan visits: the brain tells the pet, the robot shows on the island, the real one reacts through an event rule.
- S5.6 The brain may write the postcard text. One model call per trip at most, off by default, cost shown first.
- S5.7 Brain gone, wrong token, garbage or a 1 MB message: the pet plays on.
- S5.8 On USB it stays connected. On battery it connects when picked up, for 20 s at most.

Open: a desk is told when it is offline, messages do not queue. Body events (`/api/events`) use a second token. Both are read from the code and docs of AgentChan, not tried with a stick.

## Sprint 6: Claude
- S6.1 Pairs over Bluetooth with the Claude desktop app, using the protocol of `claude-desktop-buddy` (needs the app's developer mode).
- S6.2 Idle, working, waiting for you and done each show as something the pet does.
- S6.3 Shows only. Approving from the stick is a separate decision.

## Later, each needs its own yes
- It hears you: blow and clap, screen lit only, sound never stored or sent.
- Visits between two sticks. Needs a second stick.
- Family: a grown pet lays an egg, at most 4 on the island.

## Security
Wi-Fi password, and from Sprint 5 the token, live in the stick's flash, never in git or logs. The flash is not encrypted: who holds the stick can read them. The link to the brain is plain HTTP on the home network, like the robot's. The desk token opens nothing else and can be revoked.

## Not doing
Death, meters, shop, currency, menus of mini-games, accounts, voice chat on the stick. StackChan talks better.
