# Decisions

- 2027-01-02: A party has three guests at most, the closest friends, and one
  who is visiting is among them. The family joins on top and does not take a
  place. With company it runs in three turns: line dance, song, ball.
- 2027-01-02: A friend who is there comes on the outing and shares kite,
  fishing, stars and painting. It is decided when the outing starts and is not
  saved. Painting is indoors, so a friend outside comes in for it and goes out
  after.
- 2027-01-02: Fixed: the outing menu opened again right after closing, because
  the errand that opened it was never cleared.
- 2027-01-02: Playing together needs no new save fields: a visit is not saved,
  so what is shared with a friend is kept only while they are there. Friendship
  grows once a visit. The duet is our own tune; if you gave him a tune of your
  own he plays that one, and the friend only keeps him company.
- 2027-01-02: The other feasts (Valentine, spring, harvest, your birthday): your birthday wins over the rest and its visitor comes on the eve; his own birthday keeps its cake and pushes nothing aside; spring has no visitor or present; the beach is only a crab by the umbrella, not a feast. Presents use free bits 7, 13 and 14, so the save version stays.
- 2027-01-02: Outings are a menu of 24 real places, each drawn, not 72 cards.
  Four are open at first, one more every 4 outings, the far ones only when he
  is grown. Chores and desk hobbies stay in his diary only. The count of
  outings is saved, save version 17; old saves start at none.
- 2027-01-02: Five seconds of unbroken movement with three hard knocks (over
  2 g) is a pocket, not a person teasing him: the screen goes off and the
  temper those knocks gave him is taken back. It stays dark while shaken, since
  only a pick-up after lying still wakes it. Shaking him on purpose for that
  long also puts him away.
- 2027-01-02: Halloween and Easter come from the same calendar as the winter
  feasts; Easter is computed, not a fixed week. Ghosts knock on the 31st
  itself, the bunny comes on Easter morning. The eggs found are five bits next
  to the presents, so the save stays at version 16.
- 2027-01-02: Feasts (winter first). The date alone drives them, so nothing is
  saved but who has been: year and one bit a feast, in spare bytes, save
  version 16. Visitors come at 18:00 on the eve, as he sleeps from 21:00; the
  New Year party moves from 18:00 to 20:00 to meet the fireworks. A missed
  visit still gives the present in the morning: nothing is lost by being away.
- 2027-01-02: On holiday he keeps his home bedtime, 21:00, not 22:00. The owner
  liked that he sleeps at night and saw it stop. The trip clock counts whole
  hours from the start, so a holiday night can still run up to an hour late.
- 2027-01-01: His website is put together by the Hub from his number and what
  he likes best, not by AI: free, the same every visit, works offline. Art,
  film and song are drawn or written by the Hub; no video or music files, so
  nothing to host and nothing with a licence. The owner's button makes a new
  arrangement. Kept in his home as three small keys; the save is untouched.
- 2027-01-01: Cardputer ADV and StickS3 use M5Unified (MIT) for screen, sound,
  motion and power. The drivers are the maker's own, and we have neither device
  to debug ours on. The Plus2 code is untouched. One S3 firmware serves both.
- 2027-01-01: No PSRAM on the S3 boards (on the Cardputer its pins drive the
  screen). So no photo buffer: a picture goes straight to flash, and Wi-Fi
  leaves its fast paths out of internal RAM. No clock chip: the system clock.
- 2027-01-01: Sprint 33 is ticked in the plan but had never run on hardware and
  most of it was not written. The spec now says what exists.
- 2027-01-01: "make me a hat" draws and gives at once, no three tries: by voice
  there is nothing to choose with. The AI draws the pixels; without it only the
  nouns the offline Maker really has, never a stand-in shape. The speech slot is
  freed before the AI is asked, since a drawing is slow.
- 2027-01-01: The Hub writes down AI and voice talk, the last 100 lines of each
  stick, on the AI page. To see what he made of your words. Text only, never
  sound or keys.
- 2027-01-01: One shake no longer makes him cross; it takes about four in a few
  minutes. Shaking is play as often as it is rough.
- 2027-01-01: "guitar" and friends have him play. "play guitar" used to throw
  the ball, on the word "play". A tune you ask for is heard even if no button
  was pressed lately.
- 2027-01-01: Spoken words that match no command go to the brain, when it is on.
  Known words stay local: instant and free. The brain may only pick from a
  fixed list and reply in 16 characters, so a strange answer does no harm. It
  obeys the same off switch and daily limits. The words (not the sound) leave
  for that provider.
- 2027-01-01: The bottom button's menu has two levels, like the side button's.
  One row of 25 was too long to walk. It costs one more press. Opening a group
  never acts; only a thing does. The Hub's guide groups the same way.
- 2027-01-01: Bad moods and menu names can each be turned off, both on by
  default, on the setup page and the Hub. Off: never cross, sad or lonely, and
  nothing builds up; hunger, tiredness and boredom stay, they are the game.
  Settings version 3, 252 to 256 bytes: older ones load and keep the Wi-Fi.
  Firmware older than this would not read the new settings.
- 2027-01-01: The Hub's Life tab shows the hidden levels, four counts and two
  graphs of the last 14 days, drawn as plain SVG, no script library. The Hub
  keeps one reading an hour for 90 days.
- 2027-01-01: He has two hidden levels, how lonely he is and how much he loves
  you, and moods you can mend: cross, sad, lonely, besides hungry, tired and
  bored. The stick shows a face and a bubble, never a bar. Only you cure
  loneliness. Full after about three days alone; love falls one point an hour
  while he is lonely or starving. Nothing is permanent. Save version 15, same
  size, two spare bytes; older saves start content.
- 2027-01-01: An open menu shows the picked item's name at the bottom of the
  screen. The icons alone did not say enough. It may cover his feet while the
  menu is open.
- 2027-01-01: The README, manual and setup guide claim only what the stick and
  the Hub really call. The beam, Travel Radar, StreetPass, IR wand, Cardputer
  port, live AI reactions and written postcards have code but no caller, so they
  are not advertised.
- 2027-01-01: "Sleeps after" works again and is back on the Hub. On battery the
  screen goes off after the owner's choice (1 min by default), sooner when the
  battery is low. This replaces the 10 minute timeout of 2026-12-30: that made
  the setting dead and drained the battery. USB is unchanged.
- 2027-01-01: Instagram is gone from the Hub. It needed a professional account,
  a Meta app, a token and a Hub reachable from the internet, for little gain.
  The pet's own page is its space. Reddit drafts went too: nothing ever made one.
  With them the Sharing tab and the privacy filter, which only filtered posts. An
  old `social.json` is no longer read and stays out of backups.
- 2027-01-01: Big buffers live in PSRAM. Static arrays had left 1.3 KB of
  internal RAM, so starting Bluetooth on USB aborted the stick in a loop. Over
  1 KB, use `malloc` once, not a static array. Bluetooth now checks for room
  and gives up instead of aborting. 22 KB of static DRAM is free.
- 2027-01-01: The Hub is grouped by who a setting belongs to. A pet's page has
  four tabs (Diary, Photos, Life, Tree) and a cog with six groups. The Hub's
  Settings has four: General, AI & voice, Channels, Server. The Homes tab
  repeated the front page and is gone.
- 2027-01-01: Each pet has its own look (colours, banner, motto) on the Hub.
  It starts on the shared cream and navy theme, now the official one, and the
  pet changes it as it grows, from its seed and habits, so it works with the
  Brain off. The owner can pin a look. The stick's screen does not change.
  `design/brand.css` holds the cream and navy values the theme knobs cannot
  express.

- 2027-01-01: Spoken commands are a fixed list of English words, matched on
  the Hub. No conversation and no model deciding what to do. The sound goes
  from stick to Hub as IMA-ADPCM and is not kept.

- 2027-01-01: Speech to text is a setting: off, Parakeet next to the Hub, or
  any OpenAI-style endpoint. No AgentChan needed. Parakeet unified English
  (int8, sherpa-onnx) runs in its own optional container, so the Hub's image
  and memory do not change; the model is pinned by sha256. This supersedes
  "Voice still stops at the Hub".

- 2027-01-01: Of the stick's settings only the town was missing from the Hub.
  Wi-Fi and the Hub's address and code stay on the stick: a mistake sent from
  the Hub would cut him off. A finished network visit now hands back only what
  it learnt, so it cannot undo a setting that arrived meanwhile.

- 2027-01-01: The manual is one file, `docs/MANUAL.md`, built into the Hub
  with a small renderer of our own: no new crate. Growth pictures are a sheet
  drawn by the stick's own code (`sim/run.sh` writes `server/src/growth.png`).

- 2027-01-01: His body follows how he is kept (weight and fitness). Both are
  saved in two spare bytes of the old save, so it stays the same size (version
  14). Both drift back with time, so nothing is lost for good.

- 2027-01-01: Claude's character packs get a `chars` partition of their own
  (2 MB at the end of the flash), written raw: no file system. One pack at a
  time. It shows on a Claude screen, not in place of the pet.

- 2027-01-01: The stick answers Claude. A open a waiting request first, A
  allows once, B denies, C leaves it for the computer. Nothing is pressed for
  the first half second, and a request is answered once. This supersedes "It
  shows, it never approves" (2026-12-30).

- 2027-01-01: A short A listens (press again to send, 5 s at most); B opens
  the tool row. Voice still stops at the Hub: no speech to text yet.

- 2027-01-01: Fixed memory is full (about 2 KB left), so the Claude state and
  the tune buffers live on the heap. New buffers go there too.

- 2027-01-01: Local `rtttl/` folder library & live `rtttl.com` search in Hub:
  gitignored `rtttl/` so copyrighted pop melodies stay local, added `tune::folder()`,
  `tune::library()`, `tune::save_to_folder()`, and `tune::search_online()` in
  `server/src/tune.rs` (normalizing `,64` → `,32` and truncating cleanly at a
  note boundary to `<= 511` bytes). Added Local Library + live `rtttl.com`
  search and 1-click "Save & Teach" to `/h/{slug}?tab=settings`
  (`GET /h/{slug}/tunes/search`, `POST /h/{slug}/tunes/pick`).

- 2027-01-01: No tune pack: the owner did not like any of them on a guitar.
  The Hub sends only what is pasted or loaded, and `tunes/` is gone. This
  supersedes both tune entries below; **Test** stays.

- 2027-01-01: Silencing is per pet (Telling you tab). The Hub-wide Quiet switch
  is gone: it sat on a page about Mail and ntfy, and its job was a pet's. A
  silence set there before the update ends. The Channels page keeps only the two
  services.

- 2027-01-01: The tune list grows with melodies older than copyright only, 15
  now. Songs still in copyright stay out, as before; the owner can paste their
  own. **Test** plays a tune in the browser, so the stick is not needed to choose.

- 2027-01-01: His save outgrew the link: as hex it is 1673 bytes on the stick
  (limit 1100) and 1648 characters on the Hub (limit 1024). The stick hung up
  and retried for ever, so nothing from the Hub arrived, and no backup had been
  kept since the save passed 512 bytes (2026-12-30). A `static_assert` now
  stops a build whose save does not fit, and the Hub takes up to 4096. Static
  memory is nearly full, so the stick sends straight from one buffer instead of
  copying into a second.

- 2027-01-01: Tunes go to the stick from the Hub (`tune`, answered by `tuned`).
  The pack in `tunes/` holds only melodies older than copyright and one of our
  own, because the repository is public. Your own copy of anything else can be
  pasted on the Hub or the setup page. The Hub checks a tune with the same
  rules as `core/song.cpp`, so it never queues one the stick would refuse.

- 2027-01-01: Live Radio/Grove drivers (Sprint 34) & Push-to-Talk Voice
  Streaming (Sprint 35): added `main/radio.h/.cpp` (ESP-NOW RX/TX queue with
  GPIO19 IR blink feedback and passive Wi-Fi BSSID Travel Radar scan),
  non-blocking Grove I2C ENV III/IV + RFID/NFC polling in `main/board.cpp`,
  pure-C++ 4:1 IMA-ADPCM codec + JSON voice framing in `core/voice_stream.h/.cpp`
  (lazy PSRAM/heap PTT buffer in `main/main.cpp` to preserve `.dram0.bss`), and
  Hub `"voice"` WebSocket handler in `server/src/link.rs` with AgentChan
  forwarding and instant pet reply.

- 2026-12-31: Sprint 33 (Cardputer-Adv Port & Plus2 Pokéwalker Ecosystem)
  completed: added `core/cardputer.h/.cpp` (56-key keyboard shortcuts, direct
  offline/online pet chat, typing mini-game, ES8311 16-bit PCM formant
  Animalese synthesizer, hostile-input-capped MicroSD mod-pack parser, and
  atomic CRC-32 chunked ESP-NOW Pet Transfer between Cardputer-Adv and Plus2).
  Added `sdkconfig.cardputer_adv` and `CONFIG_IDF_TARGET_ESP32S3` pin/ADC
  guards in `main/board.h/.cpp` so the same codebase builds both `esp32`
  (M5StickC Plus2) and `esp32s3` (M5Stack Cardputer-Adv) binaries.

- 2026-12-31: Sprint 32 (IR Magic Wand & Grove Add-Ons) completed: added
  `core/addons.h/.cpp` (`nec_frame()`, `trigger_wand()`, `apply_env()` for room
  temp/pressure reactions, and `apply_nfc_tap()` for deterministic Amiibo-style
  NFC rewards with 1/day per UID cooldown). Wired 38 kHz NEC IR emitter on
  `GPIO19` (`LEDC_TIMER_2`/`LEDC_CHANNEL_2`) in `main/board.cpp` and `main/main.cpp`.

- 2026-12-31: Sprint 31 (Offline ESP-NOW Beam, BLE StreetPass & Pocket Travel
  Radar) completed: added `core/beam.h/.cpp` (32-byte CRC-16 ESP-NOW packet
  codec with 8-slot replay guard for Visit/Gift/Duel/CoHatch, plus 12-byte BLE
  StreetPass beacon with 6-hour per-peer cooldown) and `core/radar.h/.cpp`
  (privacy-safe FNV-1a BSSID hash ring buffer, `>= 3` unseen APs threshold,
  2-hour cooldown, 2/day cap). Added both to `main/CMakeLists.txt`.

- 2026-12-31: Sprint 30 (Branching Evolutions, 1-in-64 Shiny Variant &
  Collectible Encounter Cards) completed: added deterministic `evolution_form()`
  (Professor, Captain, Rockstar, Astral, Chef) and `is_shiny(id)` (`(id & 63) == 7`,
  exact 1-in-64) in `core/life.h/.cpp` with distinct pixel gear and sparkle aura
  in `core/render.cpp`, exposed via `pet_json()`. Added `server/src/cards.rs`
  minting Legendary/Epic/Rare Collectible Encounter Cards at `/p/{slug}/cards`
  and standalone downloadable SVG trading cards at `/p/{slug}/card/{id}.svg`.

- 2026-12-31: Sprint 29 (Pokéwalker, Critter Dex & Sky Rares) completed: bumped
  save format to v13 (`SAVE_SIZE = 824`, keeping v1–v12 loading cleanly) to
  persist `critters` (12-bit Critter Dex bitmask), `walk_bank`, and `wishes`.
  Every 500 real steps spawns a wild critter (`A` befriends + shells), exposed
  in `pet_json()` and rendered as a **Critter Dex (`X / 12`)** card on the Hub.
  Added post-rain pixel rainbow, late-night shooting stars (`A` to wish), and
  full-moon Moon Spirit visitors.

- 2026-12-31: Sprint 28 (Sensors & Comfort) completed: added pure-C++
  `face_down()`, `flick_detect()`, and `beat_detect()` in `core/sense.h/.cpp`
  plus `Power::dock` in `power_policy()`. Wired Face-Down Stealth Mode (instant
  mute + screen off), Wrist-Flick Fishing (cast & yank), PDM Mic Music Beat
  Dance (60–200 BPM + pixel headphones), and USB-C Desk Dock live clock badge
  across `core/game.h/.cpp`, `core/render.cpp`, and `main/main.cpp`.

- 2026-12-31: Specced and planned Sprints 28–33 in `docs/specs/hardware_pokemon.md`,
  `docs/specs/cardputer_adv.md`, and `docs/PLAN.md`: Sensors & Comfort (28),
  Pokéwalker/Critter Dex/Sky Rares (29), Branching Evolutions/Shiny/Encounter
  Cards (30), Offline ESP-NOW Beam/BLE StreetPass/Travel Radar (31), IR Magic
  Wand & Grove ENV/RFID (32), and the dual-board Cardputer-Adv (`esp32s3`) port
  with atomic Plus2 Pokéwalker transfer (33). Chose ESP-NOW for offline
  stick-to-stick beam because M5StickC Plus2 has an IR TX LED (GPIO19) with no
  onboard IR receiver.

- 2026-12-31: Animalese character voice synthesizer: added pure-C++
  `animalese()` and `animalese_length()` in `core/voice.h/.cpp` that turns pet
  speech bubbles (`g.says`) and opened mail into melodic piezo syllable blips
  tuned to `species`, `stage`, `Gene::Voice`, `mood`, and punctuation prosody
  (`?` rises, `!` bounces, spaces/commas pause), capped at 32 chars and wired
  into the 10 ms `sing` timer in `main/main.cpp`.

- 2026-12-31: Hub UI/UX, Channels & AgentChan Pairing Overhaul: rebuilt System
  pages (`/system`, `/system/basics`, `/system/channels`) into a responsive
  `.sys-grid` of `.sys-card` panels with horizontal scrollable `.sys-tabs` and
  fixed `.pill-tabs` to 4 columns (`Diary | Pictures | Life | Tree`). Expanded
  pet notification channels from 4 to 7 (Telegram, Email, ntfy, Discord, Slack,
  Pushover, Webhook / Home Assistant) with dynamic per-channel form tips,
  surfaced every pet's channels directly on `/system/channels`, enforced Gmail
  App Password guidance with automatic whitespace stripping, and simplified
  AgentChan pairing with 2-step instructions and auto-formatted pairing codes.

- 2026-12-31: Hardware PDM mic driver for Blow & Clap + Visits between two
  sticks: added pure-C++ `mic_detect()` in `core/sense.h/.cpp` (distinguishes
  sharp clap impulses from sustained wind blows with ambient floor tracking and
  cooldown) wired to M5StickC Plus2's SPM1423 PDM mic (`GPIO0`/`GPIO34`,
  `esp_driver_i2s`) in `main/board.cpp` + `main/main.cpp`. Added stick-to-stick
  visits via Hub (`HubMsg::Visit` + `apply_visit()` in `core/hub.h/.cpp`,
  `kin` in `pet_json()`, and `POST /h/<slug>/visit_stick` in `server/src/system.rs`).

- 2026-12-31: Pet-published mini-website (`/p/<slug>/site`), blow & clap mic
  reactions (`Input::clap`, `Input::blow`), and Push-to-Talk hold (`A`+`B` for
  0.6 s with pulsing `MIC` HUD indicator, no wake word) added across `core/`
  and `server/src/life.rs`.

- 2026-12-31: Parked PetGram community gallery spec in `docs/specs/petgram.md`
  and `docs/PLAN.md` (`## Later`), comparing GitHub Pages + Actions vs.
  Cloudflare Workers + R2 + Pages (recommended when built).

- 2026-12-31: 72 activities, standalone Hub + Level 5 AgentChan (Push-to-Talk &
  Control), and AI novel surprises: expanded `core/activity.h/.cpp` to 72
  activities (VIP encounters, concerts/records, tech/maker/PC/websites/quantum
  university, nature/camping/paragliding/astronomy, world countries & 7
  Wonders). Updated `README.md` with "A virtual pet with a very interesting
  life." and the 5-level model: Hub works 100% standalone (Level 3), AI in Hub
  (Level 4, including `director::invent_surprise` for novel Maker activities),
  and optional AgentChan (Level 5: `push_to_talk` with no wake word, `HubMsg::Control`
  for pet/game/StackChan/Home Assistant control).

- 2026-12-31: Growth rate (1 human day = 3 pet months) and RNG seed mixing:
  updated `stage()` in `core/life.cpp` so 4 human days = 1 pet year (Baby <1y
  / 4d, Toddler 1–5y / 4–20d, Pupil 5–12y / 20–48d, Teen 12–18y / 48–72d,
  Grown 18–60y / 72–240d, Elder 60y+ / 240d+), with pet birthdays every 4 human
  days. Added `stir_rng(g, entropy)` in `core/game.cpp` (avalanche-mixing
  `g.rng`, `g.id`, and live entropy/ESP32 TRNG) across boot, offline life, and
  random activity picks.

- 2026-12-31: 24 daily, common, fun & uncommon activities: added
  `core/activity.h/.cpp`, `Scene::Activity`, `Go::Activity`, and Hub guide
  entry. Covers 4 weighted tiers (Mundane: groceries, bus ride, library,
  laundry, post office, coffee; Common: sightseeing, museum, cathedral, park
  walk, cinema, farmers market; Fun: pool party, snowboarding, target range,
  casino, bowling, karaoke; Uncommon: hot air balloon, aquarium, botanical
  glasshouse, jazz club, planetarium, flea market). Integrated with both
  interactive stick scenes (`A` interacts, `B` cycles, `C` exits anytime) and
  the offline life simulator (`elapse()`).

- 2026-12-31: Hub Life tab (`/p/<slug>/life`): added `server/src/life.rs` with
  a scrollable horizontal lifeline bar + range scrubber + auto-play/swipe
  slideshow of chronological milestones, photo memories, and AI-authored
  moments. Integrated with Brain (`director::life_summarize` and
  `director::life_add_moment`), guarded by the System login, off by default,
  and obeying daily cost limits.

- 2026-12-31: Written postcards (S5.6): added `director::postcard_text()` in
  `server/src/director.rs` (off by default, obeys daily cost limit, max 1 call
  per trip, sanitizes to <= 48 plain ASCII chars) pushing `{"type":"card","text":"..."}`
  to the stick. Added `HubMsg::Card` and `apply_card()` in `core/hub.h/.cpp`
  and a 2-line caption strip in `core/render.cpp` `postcard()`.

- 2026-12-31: Places by AI (Sprint 20): extended `server/src/maker.rs` with the
  4th Maker kind (`Place`, max 8 per pet in `made_places`) generating 3 themed
  destinations (plane or boat, 32-bit cave seed, RGB565 wall/floor/accent
  palette) and pushing `{"type":"place",...}` to the stick. Added `HubMsg::Place`
  and `apply_place()` in `core/hub.h/.cpp`, `cave::enter_custom()` in
  `core/cave.h/.cpp` (every AI place runs through the same `cave::solvable()`
  BFS check so AI can never send an unfair map), and `"cplace"` NVS persistence
  in `main/main.cpp`. Not tried on a stick yet.

- 2026-12-31: Caves (Sprint 19): added `core/cave.h/.cpp` for daily top-down
  procedural caves (5–9 rooms, 15×8 tile grids, keys, locked doors, pushable
  blocks, jumping critters that send him to the last door without losing, and a
  treasure chest). Every generated cave passes `cave::solvable()` BFS over both
  room tiles and `(room, has_key)` state (verified across 10,000 seeds in
  `caves_10000()`, GA6). Wired `Scene::Cave` in `core/life.cpp` and
  `core/scenes.cpp`. Not tried on a stick yet.

- 2026-12-31: Walk in the places (Sprint 18): added `core/place.h/.cpp` for
  3-screen-wide walkable Paris, Rome, and new Pisa (Leaning Tower landmark and
  souvenir in `core/world.cpp`), each with 3 collectible finds and a short
  no-losing mini-game (Paris stairs + birds, Rome 3 arches, Pisa tower balance)
  that awards 2 shells. Collecting all 3 items awards a gold-framed postcard in
  `core/render.cpp`. Bumped save format to V12 (`SAVE_SIZE = 816`) to persist
  `place_finds` and `pisa_visited` while keeping V1–V11 saves loading cleanly
  (GA5, GA9). Not tried on a stick yet.

- 2026-12-30: The maker (Sprint 15): added `server/src/maker.rs` with a Maker
  tab (`/h/<slug>?tab=maker`) that generates 3 pixel-art tries offline for
  clothes (hat), toys, or furniture, previews each on day and night islands,
  lets the owner edit any pixel, stores up to 32 things per pet on his shelf,
  and pushes `{"type":"made","k":1..3,"w":W,"h":H,"px":"..."}` to the stick.
  Added `MadeThing` in `core/game.h`, `HubMsg::Made` + `apply_made()` in
  `core/hub.h/.cpp`, rendering in `core/pet.cpp` (hat) and `core/render.cpp`
  (toy outdoors, furniture indoors), and separate `"made"` NVS persistence in
  `main/main.cpp` so custom items survive restarts without bumping Save V11.
  Not tried on a stick yet.

- 2026-12-30: His things and gifts (Sprints 11 & 12): expanded `core/shop.h/.cpp`
  from 12 to 24 items (5 home items: Globe, Cactus, Star lights, Aquarium,
  Record player; 3 garden items: Swing, Lanterns, Bird house; 4 toys: kites,
  gold ball, mega bubbles) with unlock rules and live rendering inside/outside
  the house, keeping Save V11 unchanged (64-bit `owned` bitmask + `last_gift_day`
  in existing spare bytes). Added wrapped gift boxes (`give_gift` / `open_gift`),
  trait-based love/like/puzzled reactions, sweetheart date bonus, free birthday
  gifts, and weekly close-friend gifts. Not tried on a stick yet.

- 2026-12-30: Adaptive power, offline life, new rides, friend visits, seasonal
  festivals, and Hub icons: `power_policy()` dims to min backlight at 5 fps
  after 30 s idle on battery (10 min timeout >50%, proportional 15–50%, 30 s
  under 15% with top-right low-battery icon; USB stays bright up to 30 min).
  `elapse()` simulates offline activities and `welcome()` catches him doing
  something on wake. Added Motorbike and Jeep rides (`Grown+`), Friend's House
  visits (`Go::Visit`), all seasonal festivals (Christmas, New Year, Valentine,
  Spring Break, Easter, Beach Day, Halloween, Harvest, Pet Birthday, Owner
  Birthday stored in Hub Basics), plus `/favicon.svg` and `/manifest.json`.

- 2026-12-30: Games and wheels (Sprint 17): `core/arcade.h/.cpp` (Catch, Hop,
  Runner — 60 s rounds, no losing, 1–3 shells capped at 10/day, `B` switches
  game, `C` exits anytime) and `core/ride.h/.cpp` (Skateboard, Bicycle with
  bell on `B`, Electric Scooter for Teen+ with night headlight — one-hand
  controls, autonomous shore cruising, helmet always on). Added `Go::Play`
  (bit 21) and `Go::Ride` (bit 22) and Hub guide icons. Not tried on a stick
  yet.

- 2026-12-30: Out in the world (Sprint 23): `server/src/social.rs` adds per-pet
  Instagram (`off` / `ask` / `auto`, max 3/day) and Reddit (`off` / `ask`
  drafts with Copy button) under each home's **World** tab (`/h/<slug>?tab=social`).
  Both default to off. Every outgoing draft passes through a deterministic
  privacy filter (`social::sanitize`, tested on 100 planted posts) that strips
  owner name, address, Wi-Fi, work words, emails, IPs, URLs, times, and Claude
  references, and replaces home town with `"the island"`. Tokens live in
  `social.json` (`0600`, excluded from backups and never rendered). Tried
  against a fake Instagram API only.

- 2026-12-30: A brain (Sprint 14): `server/src/director.rs` + `HubMsg::Act` in
  `core/hub.h/.cpp` let an optional AI model react inside a strict fixed list
  (`do`, `emote`, `say`, `sfx`). Off by default; API keys live in `ai.json`
  (`0600`, out of backups and pages); per-pet and global daily cost limits stop
  calls when reached and show `"At daily limit"` in System → Brain. The stick
  re-validates every directive and drops it whenever asleep, away, or busy.
  Tested against a mock provider; not tried against a live provider yet.

- 2026-12-30: The village (Sprint 16): `core/street.h/.cpp` implements three
  deterministic classmates (derived from pet `id`, so they stay identical across
  school, village, and restarts with no save format bump), a scrollable 600 px
  village street to the left of the island (`Go::Village`, bit 20), café
  (coffee for Teen+, cocoa before, 2 shells for 90 s of quick steps), bakery
  (1 shell, morning/early afternoon), fruit stall (2 shells), village square
  with classmates and time-of-day folk (baker morning, fisher midday, musician
  at dusk, nobody in a storm), shop doorway, and autonomous visits with no
  button pressed. Open questions take the spec defaults. Not tried on a stick
  yet.

- 2026-12-30: Several tunes per feeling, and five numbers per pet. Joy, dancing
  and purring take turns; singing, toys and proud moments have their own tune.
  Voice, tree, world, life and manners each get a five-digit number derived from
  `Game::id`, drawn when the egg opens, so nothing more is saved and a pet that
  already lives gets them too. A pet without an id is as before. Visits and
  small talk come 0.7 to 1.3 times as far apart. Not tried on a stick yet.

- 2026-12-30: Shells and wardrobe (Sprint 10): `core/shop.h/.cpp` holds the
  shell economy (10 daily-capped sources + one-time milestones, 0..9999 clamp,
  strict forward-day midnight reset so setting the clock back never pays twice),
  12 wearable items (hats, glasses, scarves), the beach stall (`Scene::Shop`,
  live preview + 10 s undo) and indoor wardrobe (`Scene::Wardrobe`). Save format
  V11 (808 bytes) adds `shop::State` (32 bytes); V1 to V10 saves load and grant
  up to 200 retroactive shells once. Shells and wardrobe stay across generations
  when he leaves for space. Open questions take the spec defaults. Not tried on
  a stick yet.

- 2026-12-30: Pets can be renamed from the Hub (pet Settings tab); the custom
  name is stored per generation in `kv` so stick reconnects never overwrite it.
  Notifications and Telegram replies append a deep link to the pet's page (or
  directly to `/p/<slug>/show#p<id>` when a picture is attached) whenever a
  `public_url` is set in System Basics or `PUBLIC_URL`.

- 2026-12-30: Web Hub and pet pages are phone-first and match the stick's visual
  world (Diego). `server/src/app.css` layers Day Island (light) and Starry Night
  (dark) palette tokens from `core/render.cpp` over `design/tokens.css`, with a
  sticky top bar, one-tap Day/Night theme toggle, navy-and-gold screen bezels
  and segmented tabs, polaroid-framed photos, touch-friendly slideshow controls,
  44px touch targets, and a collapsible Menus guide on mobile (`<= 900px`). Drag
  reordering on the Hub only enables on fine-pointer devices so touch scrolling
  stays smooth.

- 2026-12-30: Long trips (Sprint 22): deterministic multi-day plans in
  `core/journey.h/.cpp` so the stick can be off for days and still know where
  he is and which pictures he took. Save format V10 (776 bytes) holds the
  40-byte trip state and a separate 12-slot album of 24-byte trip pictures, so
  the 48 user polaroids in flash are never overwritten. Older saves V1 to V9
  load; older firmware cannot read V10. Open questions take the spec defaults:
  up to 7 days, he does not leave without asking, first three places are the
  Alps, Sardinia, and Rome and Pisa. Added `Go::Holiday` at the end of `Go`
  (bit 17, globe icon) so existing `has` bitmasks stay compatible. Not tried on
  a stick yet; later places, AI-made places and tilt rides wait on Sprints 15,
  17 and 20.

- 2026-12-30: The more you are with him, the more he and his world grow
  (Diego). Menus slide, with an arrow back, and bubbles stay below them. The Hub
  shows a guide to his menus: only what he has, so the rest stays a surprise.
  The stick sends it as `has`, a bit per thing; older firmware gets the basics.
  The guide's pictures are drawn by the stick's own code (`sim/run.sh`).

- 2026-12-30: Who he is is a tree (Sprint 21). One list, `core/twigs.def`, read
  by the stick and the Hub, so only its fixed words reach a public page. A twig
  is saved by its place in the list: add at the end, never move one. Save format
  V9 (440 bytes): older saves load and get their tree once, older firmware
  cannot read V9. The Hub keeps one tree a night for good. The spec's open
  questions take its defaults: you cannot name what he loves, and the tree is in
  the garden. The AI parts are not built.
- 2026-12-30: The blog is now a diary: one post a day, built from the day's
  news by fixed rules, no AI and no cost, with up to three pictures. Pictures
  have a page of their own, by album. Only listed kinds of news go in: what you
  type to him is never on a public page (the old blog showed it; it was never
  deployed).
- 2026-12-30: The README keeps the surprises (Diego): no lists of eggs, coats,
  places or later life, one picture at the top, the rest in words. It opens with
  four levels: the stick, on Wi-Fi, with the Hub, AI through the Hub. Level 4
  today is only the AgentChan relay, and says so.

- 2026-12-30: He writes to you (Sprint 24): Telegram, ntfy, mail and Discord;
  you write back on Telegram. New dependencies: lettre for mail, reqwest's
  multipart for pictures. The limit of three a day counts per pet, channel and
  chat. Keys live in `channels.json`, readable by the server only, and are not
  in backups. A message cut off by a restart is not sent again. Not built yet:
  browser pings (need HTTPS), disk full, a dead key and AI limit notices,
  birthdays and love, this-or-that answers (Sprint 22), free talk by AI, and
  Slack, Signal, WhatsApp, SMS and speakers. Not tried against the real
  services, only against fakes.
- 2026-12-30: Pets have tastes, habits and can be taught. Tastes and habits come
  from the pet number, so they need no saving and never change. Disliked things
  give nothing but never take anything away. Save format V8 holds what he was
  praised for: older saves load, older firmware cannot read V8. Only a save from
  before pet numbers gets one on the next tick. Shaking no longer drops food,
  Diego's word.
- 2026-12-30: The stick shows a link icon when it hears its server, and weather
  and time of the place the pet is at, when he is out of doors. Each can be
  hidden.
- 2026-12-30: A stick with no server of its own finds one and moves in, Diego's
  word. It broadcasts `petstick?1` on UDP 8095; the server answers with its web
  port and a pairing code, and the stick pairs the usual way. Only a stick with
  nothing in the AgentChan field asks. The server answers only once it has a
  password, only private addresses, one code per asker every 5 seconds, and can
  be told to stop (System, Basics). The risk taken: the first server on the
  Wi-Fi to answer keeps the pet, and clearing the field only brings it back
  while finding is on. Broadcasts do not cross a Docker bridge, so the container
  now uses the host's network, in place of its own network and published port.

- 2026-12-30: Fixes from the Sprint 13 review. The save goes to version 7 and
  carries a pet id, so two pets with one name stay two. Older saves load; older
  firmware refuses a version 7 save, so do not go back. A restore is sent to the
  stick at most once: a lost one is pressed again, a doubled one would undo a
  day. A full diary drops the oldest of the commonest kind, so rare days last.
  The server writes one full backup a night and keeps seven. A hidden picture
  is served to the owner only.

- 2026-12-30: Sprint 13 built. The server is one static Rust program in an empty
  image, read-only, not root. Libraries, all for one job each: axum and tokio
  (web and sockets), tokio-tungstenite (the line to the agent), reqwest with
  rustls (pairing with the agent), rusqlite with SQLite inside (one file per
  home, and its own backup), argon2 (the password), sha2, getrandom, serde,
  serde_json, chrono and chrono-tz (local days), png (his pictures), tar (full
  backup), futures-util. No template engine: pages are written by hand. The
  agent's pass (agent.json) stays out of backups, like any key: after a restore
  you pair the agent again. The first password typed becomes the password.

- 2026-12-30: Proposed: he can reach you, and you him, through channels copied
  from AgentChan (Diego asked for Telegram, phone, browser, email, WhatsApp,
  Discord and more). Telegram goes first: it is free, carries pictures, and
  works both ways with no door to the outside. Each pet has his own bot; mail,
  ntfy and the like are shared. WhatsApp goes last: it bills, and lets a
  business write first only with an approved text. Browser pings wait for HTTPS.
  Never hunger or guilt, three a day, quiet at night. Channel keys stay out of
  backups. The tree of each night is kept for good, or the slider would forget
  all but the last 30 days.

- 2026-12-30: The pet server opens on a Hub and holds many pets (Diego). Each is
  fully apart; they share providers, keys and basics only. How: one folder and
  one database per stick, and the stick's own pass says which. A name in a
  column was turned down, since one forgotten filter would mix two pets.
  Instagram and Reddit accounts are per pet, not shared.

- 2026-12-30: The pet server goes on docker2, in an apps folder, when Sprint 13
  is green (Diego). The front is the pet's blog; history, settings and the rest
  sit behind a password in System.

- 2026-12-30: Proposed: who he is lives on the stick, as a tree grown from what
  he did; AI may only hang leaves on it. A long trip is worked out from one
  number, so the stick can be off for days and still know where he is. Posts to
  Instagram and Reddit are off by default and go past Diego first. Reddit gets
  drafts only: its own rules could not be read, and others say it is closed to
  new programs.

- 2026-12-30: The pet server will live in this repo, in `server/`, not in one of
  its own: the stick and the server share one language and must change together.
  Proposed, not built. AI there sends data from a fixed list and the stick
  checks it again, so the pet is whole without it. Worlds are made from a number
  on the stick first; AI only feeds the same maker and the same check.

- 2026-12-30: He shows what he feels: one of twelve small pictures and up to 16
  letters over his head, for about 3 s. One function lets them in and drops what
  it can not draw. A brain on a server can use the same door later; the lines
  he has now stay as the fallback. He never says the same thing twice running.
  Which one comes from the clock, not from the game's dice, so old tests and the
  pet's luck are unchanged. The sunglasses need free hands.

- 2026-12-30: Food and the ball are thrown and he runs for them, leaving what he
  was doing. Two snacks on a full stomach and he is stuffed for 30 s: round
  belly, no food, a slow ball. It costs him nothing and is not saved. Before,
  only a shake of the head told you he was full.

- 2026-12-30: The guitar plays tunes older than copyright (Ode to Joy,
  Greensleeves, Für Elise). A pop song's melody is somebody's, and this repo is
  public, so none goes in it. You paste your own as ringtone text on the setup
  page; it stays on the stick. Bad text is refused with the reason and the old
  tune is kept.

- 2026-12-30: The picture comes close to him, twice as big, when you touch him
  and while his hands are busy: eating, cooking, painting. After 8 s it goes
  back. It stays wide when he needs the view: fishing, the ball, the kite, a
  slide, a party, and the menu of where to go. "Wide" is the view we had; wider
  would mean drawing the world a second time, smaller. The close picture is the
  same one with bigger pixels, so nothing had to be drawn twice. Bubbles, rain
  and menus keep their size.

- 2026-12-30: The project is now M5PetStick, public, GPL v2, source only. The
  saved pet, the Wi-Fi and the pictures keep their old names in flash, so an
  update loses nothing. README pictures are drawn by `sim/`, not photographed.
  Known snag: ESP-IDF is Apache-2.0, which the FSF holds incompatible with GPL
  v2 alone. No binaries are given out; "v2 or later" would settle it.

- 2026-12-30: Pictures live in their own flash partition, 48 slots of 64 KB, raw
  RGB565 as it was on the screen: no codec, no loss, and it opens at once. The
  header is written last, so a power cut leaves an empty slot, never half a
  picture. When full, his oldest go first. He never writes over yours. You save
  them from the setup page: the stick sends nothing anywhere by itself.

- 2026-12-30: B now acts when you let go. Held 0.6 to 3 s it takes a picture,
  held 3 s it still sets the clock. No new button, no menu to open while the
  moment passes.

- 2026-12-30: He knows you are there. When all is well he waves, knocks on the
  glass, breathes on it, peeks, chases a butterfly or sneezes, about every half
  minute, never the same twice in a row. A want comes first, and any button
  ends it.

- 2026-12-30: A visit counts however it ends: screen off, bedtime, a flight, a
  trip. The screen sleeps after a minute and a visit lasts a minute, so almost
  none of them counted. The screen stays on during a lesson or a flight. With a
  clock that was never set, his own days serve as the date. The school cap goes
  on at the party when he is grown, with ten stars. A stranger becomes a friend
  only when he can really come. All found by the review.

- 2026-12-30: Love and family live in core/life.cpp, drawn in core/family.cpp. Nobody is lost: the one he loves leaves the list of friends because they live together now. Children are drawn as small shapes of their own, not as shrunk adults, so they stay sharp. They stay children: only he grows old, and they all leave together. An egg laid while the stick was off is found quietly, with no sound. Choosing a date ends a dance, or he would refuse for no reason you can see.

- 2026-12-30: From teen he flies to eight cities: Paris, Rome, New York, London, Tokyo, Cairo, Rio, Sydney. A trip is the boat trip with another map, so it saves and catches up the same way. The first is ten minutes, the rest half an hour to two hours. The middle of the trip is spent in town; press by day and he takes a photo. He brings a postcard and a souvenir for a cabinet of eight. If nobody answers the question on the way, he picks a city he has not seen. The plane is parked on the island from teen, not from grown.

- 2026-12-30: Hobbies, parties and the plane are drawn in core/play.cpp, apart from the island and the house. During a hobby he asks for nothing. Fireworks only on New Year's Eve, outside, at night, so they stay special.
- 2026-12-30: Friends, parties, hobbies and flying live in core/life.cpp. A party
  is 20 s and never cancels what he was sent to do: the errand waits. Friends are
  never the species he is, so the two are told apart at a glance. A plane cannot
  crash and stars missed cost nothing: no guilt.
- 2026-12-30: He never dies and nothing wipes him. An elder finds a ship that waits; it goes only when you put him in and press again. A+B for 3 s calls the ship at any age, where it used to start over. House, finds and caps stay; he stays as a star. Why: a pet you love must not be lost to a slip of the thumb.
- 2026-12-30: Save version 6 is version 5 with 56 bytes for the rest of his life behind it. Versions 1 to 5 still load, and a pet from before gets no party for what he already is.
- 2026-12-30: The bottom row shows only what he can do now, five in view. Why: a grown pet can do sixteen things, a baby four.
- 2026-12-30: Drawing split in three files: `pet.cpp` who, `scenes.cpp` away from home, `render.cpp` the island and the house.
- 2026-12-30: nobody dies. An old pet leaves for space when you put him in the ship, and A+B no longer wipes: it calls the ship. The house and a star stay.
- 2026-12-30: grown is now 12 days, not 7, with six stages in place of three. Eight kinds of egg, four coats.
- 2026-12-30: one new save version, 6, for all of Sprints 7, 8 and 9. One change of format, one risk. Versions 1 to 5 load.
- 2026-12-30: only a computer that typed the 6-digit code is remembered. The Bluetooth library also keeps ones that paired without it, and three of those would push yours out. Found in review.
- 2026-12-30: Claude talks to the stick over Bluetooth with the public Hardware Buddy protocol. Written from its description, no code copied. It shows, it never approves.
- 2026-12-30: Bluetooth is off by default and runs only on USB. 200 mAh does not carry a second radio.
- 2026-12-30: the external memory (PSRAM) is on. With both radios 10 KB were left without it, 78 KB with it.
- 2026-12-30: the program's partition grows from 1.5 to 3 MB. Bluetooth filled the old one. Storage keeps its address, so the pet stays.
- 2026-12-30: the Claude switch takes a spare byte in the settings. Same size, old settings load, switch off.
- 2026-12-30: a small spark stands for Claude, drawn for the game, not the logo.
- 2026-12-30: Claude waiting beats an envelope beside a sleeper: someone is held up.
- 2026-12-30: a full mailbox drops the oldest letter he is not reading, so nothing waits in memory where a power-off would lose it. Holding a button works over a letter as it does on the island.
- 2026-12-30: the websocket library is silent in the log. On a failed connect it prints the whole request, token included.
- 2026-12-29: moments go to the brain over the desk's own line, as event frames. One token. Supersedes "body events use a second token": a desk cannot hold a body token, and two secrets on a page typed by phone is one too many. AgentChan ignores these frames until it learns them; that change is small, additive and not made yet.
- 2026-12-29: a visit is the message `/stackchan`. It works with the brain as it is today, by hand or by rule.
- 2026-12-29: what the stick sends is copied to memory first. The websocket library scrambles its buffer in place; a constant in flash crashed it at the first ping.
- 2026-12-29: only the first 4 KB of a message are kept, whatever its length. Cut off mid-text it still arrives as mail, ending in "...".
- 2026-12-29: mail is its own storage entry. The save stays version 5, 80 bytes.
- 2026-12-29: written postcards (S5.6) wait: paid calls and a change in AgentChan, both to be asked for.
- 2026-12-29: petting teaches once each time he does something, not once per press. Five quick presses would have maxed a habit in one sitting.
- 2026-12-29: save version 5, 80 bytes: version 4 and traits, habits, form, skills, fish. Older firmware cannot read it, so storage is backed up before the flash. Traits missing from an older save are drawn when it loads.
- 2026-12-29: the grown form comes from what you did together, trips and fish, not from care. No bad form, no guilt.
- 2026-12-29: fishing is a fourth step of the bottom button and happens at the pond. The jetty has no room beside the boat.
- 2026-12-29: moon and seasons are computed from the date, wind from the weather already fetched and the date. Nothing new is asked of the network. South comes from the town's latitude.
- 2026-12-29: the bottom button opens a second row, house, boat, dance. Screen off moves to holding it a second; the screen also goes off by itself.
- 2026-12-29: you send it to sea, it does not ask yet. The choice at sea is top or bottom, because that is where the two buttons are. Supersedes left or right.
- 2026-12-29: 12 finds from 4 places, not 24, each with its own spot on the island. More when these are found. The first trip is 10 minutes, so you see one the first day.
- 2026-12-29: save version 4, 64 bytes: version 3 and the trip. Older firmware cannot read it, so storage is backed up before the flash.
- 2026-12-29: the pet lives in and out of one room and the camera follows. It sleeps only in its bed. The home gets better with age alone, never with chores: no guilt.
- 2026-12-29: left alone it cares for itself, down to 45, not to 0. You are still the better cook.
- 2026-12-29: the voice is sweeps played by a 10 ms timer, not by the picture loop, whose 50 ms steps are audible. Sound is no longer cut off by the clock: asleep it is silent, awake at night it may say good night.
- 2026-12-29: save version 3, 48 bytes. Versions 1 and 2 load. Older firmware cannot read version 3, so storage is backed up before the flash.
- 2026-12-29: weather and sun come from Open-Meteo, time from pool.ntp.org. No key, no account. The stick sends the town's coordinates to two decimals, nothing else.
- 2026-12-29: setup runs on the stick's own Wi-Fi, WPA2, new 8-digit password each time, shown as a QR code. Someone near who records that short session could crack 8 digits and read the home password from it. Accepted: it needs a person at the door in those minutes. Address 172.29.71.1, because 192.168.4.1 is also what some home routers use.
- 2026-12-29: the home Wi-Fi password is stored unencrypted in the stick's flash. Encrypting flash is one-way and would end easy restores.
- 2026-12-29: the clock chip keeps Central European winter time. Summer time and other towns are added when shown, so the chip never jumps.
- 2026-12-29: a storage error no longer erases storage. The pet lives there.
- 2026-12-29: the first press of A or B only shows the tools. The bag is left out of the row until there is something to put in it (Sprint 3).
- 2026-12-29: a broken or older save is migrated; tested with a real version 1 save.
- 2026-12-29: the setup page uses theme-studio, theme `warm`. The game keeps `docs/DESIGN.md`.
- 2026-12-29, proposed: the pet never dies and has no meters. Wants show as bubbles. Research on guilt is split, and a stick lives in a pocket for days.
- 2026-12-29, proposed: Diego wants a cooler Tamagotchi that grows, plays, goes on adventures like a Sim, and talks to AgentChan or Claude. The pet lives by itself; trips run on real time, steps only speed them.
- 2026-12-29, proposed: the stick joins AgentChan as a desk (`/ws/desk`), not as a robot. It calls out, holds one line and needs no audio. Claude comes over Bluetooth. The pet is whole without either.
- 2026-12-29, proposed: battery and sleep are measured before anything depends on them. No published figures for the Plus2.
- 2026-12-29: `docs/DESIGN.md` written by hand, not with theme-studio, which covers web and SwiftUI only.
- 2026-12-29: ESP-IDF only (esp_lcd, i2c, ledc), no M5 libraries. Nothing to download; the board is simple.
- 2026-12-29: game and drawing are plain C++ in `core/`, so tests and previews run on the Mac.
