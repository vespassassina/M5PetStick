# Plan

Numbers point to `SPEC.md`. Each rule in `core/` gets a failing test first. Each sprint ends on the stick, in your hand.

- [ ] **Sprint 1: the island.** Built and flashed. Open: Diego confirms tilt direction, clock and sound.

- [ ] **Sprint 2: it's alive**
  - [ ] Probe: light sleep, wake and battery log on the stick. Built; needs a day on battery for figures
  - [x] Save v2 with v1 migration, saved on action (S2.8). First, so your pet survives
  - [x] Sleep still, random walk, refuse food (S2.1, S2.2, S2.4)
  - [x] Drives and bubbles (S2.3, S2.5)
  - [x] Tool row and ball (S2.6). Bag waits for Sprint 3
  - [x] Greeting, sulk and welcome (S2.7, S2.12)
  - [x] Real sleep, battery, clock (S2.9, S2.10, S2.11)
  - [x] Weather, sun and time of your town (S2.13, S2.14)
  - [x] Setup page from the stick's own Wi-Fi (S2.15, S2.16)
  - [x] Diego: joining the Wi-Fi
  - [ ] Diego: tilt, a day on battery

- [ ] **Sprint 3: home and adventures**
  - [x] House with four things it uses by itself (S3.1, S3.2), four homes, mementos, clothes, dreams (S3.1a to S3.1d)
  - [x] Voice of sweeps (S3.1e)
  - [ ] Diego: the voice by ear, an evening and a morning with it
  - [x] Bottom button: house, boat, dance (S3.2a, S3.2b)
  - [x] Boat, timed trip, choice (S3.3, S3.4)
  - [x] Postcard, finds, placing them (S3.5, S3.6)
  - [ ] Diego: a first trip, 10 minutes
  - [x] Steps speed the boat (S3.7), counted while the screen is on
  - [ ] Diego: walk 200 steps, compare

- [ ] **Sprint 4: it grows**
  - [x] Ages and grown forms (S4.1)
  - [x] Traits, learning, skills (S4.2, S4.3)
  - [x] Island levels, wind, seasons, moon (S4.4)
  - [x] Fishing (S4.5)
  - [x] Twenty seconds with a fish, small shows, polaroids and the album (S4.7 to S4.9)
  - [x] The picture comes close when you touch him (S4.10)
  - [x] A real tune on the guitar, free ones or yours (S4.11)
  - [x] He runs for food and ball, and can be stuffed (S4.12)
  - [x] Emotes and small text (S4.13)
  - [ ] Diego: paste a tune, listen to it on the stick
  - [ ] Diego: catch a fish, take a picture, save it to the phone

- [ ] **Sprint 5: AgentChan and StackChan**
  - [x] Probe: stick pairs as a desk and shows one message
  - [x] Brain address and desk code on the setup page, and a small font for mail (S5.1)
  - [x] Mail and moments (S5.2, S5.3, S5.4, S5.7, S5.8)
  - [x] StackChan visits (S5.5)
  - [x] Written postcards (S5.6)

- [ ] **Sprint 6: Claude**
  - [x] Probe: memory left with Wi-Fi and Bluetooth on
  - [x] Paired with the real Claude app
  - [x] Approve and deny from the stick (S6.10, S6.11)
  - [x] A listens, B opens the tool row (S6.12)
  - [x] Character packs and preview (S6.13, S6.14; not yet tried on the stick)
  - [x] Four states, on the island, at home and at sea (S6.2 to S6.9)
  - [x] Body shape: chubby, slim, athletic (S6.16; not yet tried on the stick)

Sprints 5 and 6 do not need 3 or 4. They can move up.

The life, spec in [specs/life.md](specs/life.md):

- [x] **Sprint 7: grow, learn, leave.** One pet's life can be lived from egg to space.
  - [x] Save version 6, eight eggs, four coats, six stages (S7.1, S7.2)
  - [x] School and the square cap (S7.3, S7.4)
  - [x] The ship, the star, the next egg (S7.5 to S7.8)

- [x] **Sprint 8: company and hobbies.** He is never alone for long and never idle.
  - [x] Friends and parties (S8.1 to S8.4)
  - [x] Six hobbies and flying (S8.5, S8.6)

- [x] **Sprint 9: the world and love.** He sees the world and has a family.
  - [x] Eight cities, postcards, souvenirs (S9.1 to S9.3)
  - [x] Dates, a wedding, children (S9.4 to S9.6)

The shop, spec in [specs/shop.md](specs/shop.md). Proposed, not started, needs a yes:

- [x] **Sprint 10: shells.** Earn them, buy a hat, see him wear it. Save version 11. Not tried on a stick yet.
- [x] **Sprint 11: his things.** Home, garden, toys, and what opens them. Not tried on a stick yet.
- [x] **Sprint 12: gifts.** Boxes, what he loves, birthdays, friends who give. Not tried on a stick yet.

The server, spec in [specs/server.md](specs/server.md), and the village, the world and the games, spec in [specs/games.md](specs/games.md). Proposed, not started, need a yes. The numbers are names, the order is yours:

- [x] **Sprint 13: Hub and blog.** Server in Docker, on docker2: a Hub with all your pets, each in a home of his own, pictures, days, slideshow, Claude passed through, and System with history, settings, backup. No AI. Live on docker2; a real stick found it on the network and paired (2026-12-30).
- [x] **Sprint 14: a brain.** AI answers what you do, inside a fixed list. Off by default, cost and limit shown. Not tried against a live provider yet.
- [x] **Sprint 15: the maker.** Ask for a toy, clothes or furniture, see it, give it. Needs Sprint 10. Not tried on a stick yet.
- [x] **Sprint 16: the village.** Classmates, café, stalls, people. Not tried on a stick yet.
- [x] **Sprint 17: games and wheels.** Three small games, skateboard, bicycle, electric scooter. Not tried on a stick yet.
- [x] **Sprint 18: walk in the places.** Pisa is new, Paris and Rome open up. Save version 12. Not tried on a stick yet.
- [x] **Sprint 19: caves.** A new one each day, made from a number, always one you can finish. Not tried on a stick yet.
- [x] **Sprint 20: places by AI.** Ask for a place, he flies or sails there. Needs 15, 18 and 19. Not tried on a stick yet.
- [x] **Sprint 21: who he is.** Tastes, skills, a mind of his own, and the tree on his blog. Without AI; what is not built is listed in [specs/personality.md](specs/personality.md). Not tried on a stick yet.
- [x] **Sprint 22: long trips.** Days in the Alps, Sardinia, Rome and Pisa, with pictures. Spec in [specs/trips.md](specs/trips.md). Needs 21. Not tried on a stick yet.
- [x] **Sprint 23: out in the world.** Instagram and Reddit drafts (removed 2027-01-01). Needs 13, 14 and 21. Tried against a fake Instagram API only.
- [x] **Sprint 24: he writes to you.** Postcards and big days on your phone, by Telegram, ntfy, mail or Discord, and you can write back on Telegram. Tried against fake services only. Browser later, it needs HTTPS.
- [x] **Sprint 25: his own way.** Food, petting and toy menus, tastes, quirks, he learns from praise. No more shaking for food. Spec in [specs/habits.md](specs/habits.md).
- [x] **Sprint 26: menus you can read.** Sliding menus with an arrow back, bubbles below them, and a guide to his menus on the Hub. Not tried on a stick yet.
- [x] **Sprint 27: no two alike.** More tunes, and each pet has his own voice, tree, island and manners. Not tried on a stick yet.
- [x] **Sprint 28: Claude and growing.** Claude buddy (requests, voice key, packs), body shape, manual and growth pictures on the Hub, town from the Hub. Voice is not turned into text. Not tried on a stick yet.

Hardware, Pokémon & Tamagotchi expansion, spec in [specs/hardware_pokemon.md](specs/hardware_pokemon.md) and [specs/cardputer_adv.md](specs/cardputer_adv.md):

- [x] **Sprint 28: sensors and comfort.**
  - [x] Face-down stealth mode (IMU Z-axis instant mute + screen off; pick up wakes)
  - [x] Wrist-flick fishing (IMU cast & yank on bite)
  - [x] PDM mic music beat dance (60–200 BPM detector + headphone dance)
  - [x] USB-C Desk Dock mode (always-on desk clock + workshop pet)
- [x] **Sprint 29: Pokéwalker, Critter Dex and sky rares.**
  - [x] Step-driven wild encounters (12 critters, 500-step bank, Save v13) + Hub Critter Dex
  - [x] Real weather & sky rares (post-rain rainbow, late-night shooting stars + wish, full-moon visitor)
- [x] **Sprint 30: evolutions, Shiny and Encounter Cards.**
  - [x] Personality-driven branching Grown/Elder forms (Professor, Captain, Rockstar, Astral, Chef)
  - [x] 1-in-64 deterministic Shiny sparkle coat on hatch
  - [x] Hub Collectible Encounter Cards binder + downloadable SVG trading cards
- [x] **Sprint 31: offline Beam, StreetPass and Travel Radar.**
  - [x] ESP-NOW offline stick-to-stick beam (Visit, Gift, Duel, CoHatch) + GPIO19 IR blink
  - [x] BLE StreetPass beacon & peer dedupe ring buffer
  - [x] Privacy-safe Wi-Fi BSSID Pocket Travel Radar
- [x] **Sprint 32: IR Magic Wand and Grove add-ons.**
  - [x] GPIO19 RMT IR Magic Wand / mischievous prank toy
  - [x] Plug-and-play Grove I2C drivers for ENV III/IV (temp/humidity/pressure) and RFID/NFC Amiibo-style cards
- [x] **Sprint 33: Cardputer-Adv port and Plus2 Pokéwalker ecosystem.**
  - [x] Dual-board ESP-IDF build (`esp32` Plus2 + `esp32s3` Cardputer-Adv sharing `core/`)
  - [x] 56-key TCA8418 keyboard (direct chat, zero-phone setup, shortcuts, typing mini-game)
  - [x] ES8311 hi-fi audio (Level 5 two-way voice, polyphonic chiptune & formant Animalese, SD Pet Radio)
  - [x] MicroSD unlimited album, backups, and mod packs
  - [x] Atomic ESP-NOW Pet Transfer between Cardputer-Adv (Home Base) and Plus2 (Pokéwalker)
- [x] **Sprint 37: he hears you.** English commands by voice; Parakeet in a container or your own endpoint. Measured 2027-01-01 on a 4-core Ryzen 3: 711 MiB, about 0.15 s a phrase, computer-made voices. Not tried on a stick yet.

- [x] **Sprint 36: tunes from the Hub.**
  - [x] Seven RTTTL tunes in `tunes/` (removed 2027-01-01: not liked)
  - [x] Send, upload or forget a tune on a pet's Settings tab
  - [x] Test in the browser; silence per pet; a plainer Channels page
  - [ ] Hand check: send one, hear him play it
  - [x] Fix: his save fits the link and the Hub again (backups and messages from the Hub)
  - [x] Deploy that fix to the Hub, then see a new backup there
  - [ ] Seen once: the link dropped every few seconds after half an hour, apparently while sending a picture. Cause unknown; not reproduced

Suggested order: 28, 29, 30, 31, 32, 33.

- [x] **Sprint 38: a cleaner Hub.** Settings grouped by pet and by Hub; each pet has its own look.
  - [x] Deploy to the Hub (v2.3.0, 2027-01-01)

- [x] **Sprint 39: moods and a fuller Life page.** Moods you can mend, hidden loneliness and love for you, item names in the menu, two switches, graphs on the Life page.
  - [x] Flash the stick (v2.4.0, with Sprint 40, 2027-01-01)
  - [x] Deploy to the Hub (v2.4.0, 2027-01-01)

- [x] **Sprint 40: two-level menu, words to the brain.** Five groups under the bottom button; unknown spoken words go to the brain.
  - [x] Flash the stick (2027-01-01)
  - [x] Deploy to the Hub (2027-01-01)

- [x] **Sprint 41: guitar by voice, patience, AI log.**
  - [x] "play guitar" plays a tune
  - [x] Harder to make cross
  - [x] What was said, on the AI page
  - [x] Flash the stick
  - [x] Deploy to the Hub

- [ ] **Sprint 42: make things by voice.** "make me a red hat" and he gets one.
  - [x] Hub: wish, drawing, simple shapes
  - [x] Deploy to the Hub
  - [ ] Try it on the stick
  - Note, 2027-01-01: what really exists is in [the spec](specs/cardputer_adv.md).
- [ ] **Cardputer ADV and StickS3.**
  - [x] One S3 firmware that builds, keyboard tested in `core/`
  - [ ] Run it on each device and tick the spec's list

- [ ] **Sprint 43: his website, his way.**
  - [x] Layouts, themes, art, film, song, redecorate button
  - [x] Deploy to the Hub (2027-01-01)

## Festivals ([spec](specs/festivals.md))

- [x] **Sprint 44: winter** (2027-01-02). On the stick by 6 January if flashed in time.
  - [x] The calendar: which feast, how many things are up
  - [x] Decorating, a thing a day, house and room
  - [x] The Befana: visit, trace, present once
  - [x] Saint Nicholas, Santa, New Year fireworks
- [x] **Sprint 45: Halloween and Easter.** Ghosts, trick or treat, the bunny, the egg hunt.
- [x] **Outings.** A menu of 24 places, unlocked by going out.
- [x] **Sprint 46: the rest.** Valentine, spring, beach, harvest, birthdays; lighthouse and town street dressed.

## Together ([spec](specs/parties.md))

- [x] **Sprint 47: two can play.** Ball, toys, dancing and singing with a friend or family.
- [x] **Sprint 48: coming along.** The friend goes out with him: places, kite, fishing, stars, painting.
- [ ] **Sprint 49: parties.** Up to three guests, a line dance, a song all together, the ball goes round.

## Later


[PetGram community photo gallery](specs/petgram.md). (Blow and clap PDM mic driver + stick-to-stick Hub visits built 2026-12-31.)

## Risks
| Risk | Answer |
|---|---|
| Battery: 200 mAh, no published figures | Probe first in Sprint 2. Goal: a day in the pocket |
| Steps need the chip awake | Probe. Trips run on time, steps only speed them |
| Wi-Fi drains 200 mAh | Always on only with USB, short visits otherwise |
| Wi-Fi, Bluetooth and graphics share memory | Measured: 10 KB left without PSRAM, 78 KB with it. PSRAM is on |
| Save change loses the pet | Migration test with a real v1 save; NVS partition stays where it is |
| Too many features | Five pillars, one sprint at a time |
| AI costs money or says odd things | Off by default, a limit a day, a fixed list, checked on the stick |
| Pings turn into nagging | Three a day, quiet at night, never hunger or guilt, one switch for all |
| Someone else writes to him | Only people let in by a code; words can not change settings, spend or delete |
| Posts say something about you | Off by default, ask first, a tested filter, his own account |
