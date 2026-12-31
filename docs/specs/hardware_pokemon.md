# Hardware, Pokémon & Tamagotchi Expansion (Sprints 28–32)

All gameplay rules live in `core/` (plain C++17, zero hardware dependencies, failing test first). Hardware drivers stay in `main/`. Any save-format addition bumps the version in `core/save.cpp` while keeping older saves loading cleanly.

---

## Sprint 28: Sensors & Comfort

### 28.1 Face-Down Stealth Mode
- **Rule**: When the IMU reports the screen facing down (`az < -0.75g`, near-stationary for `>= 0.8 s`), `Input::face_down` becomes `true`.
- **Effect**: Instant mute (`hush()`), screen backlight off, no sound alerts while face-down. Picking the stick back up (`az > -0.4g`) wakes the screen immediately.
- **Done criteria**: Unit test verifies `face_down` silences sound and requests screen off; lifting restores active state without losing pet state.

### 28.2 Wrist-Flick Fishing
- **Rule**: While on the island or dock, a sharp forward pitch/accel flick (`Input::flick_cast`) casts the fishing line; when a fish bites (`g.bite > 0`), a sharp upward yank (`Input::flick_yank`) hooks and reels it in, equivalent to pressing `A`.
- **Done criteria**: Unit test verifies `flick_cast` starts fishing and `flick_yank` catches a biting fish.

### 28.3 PDM Mic Music Beat Dance
- **Rule**: Pure C++ `beat_detect()` in `core/sense.h/.cpp` tracks short-window RMS energy vs. a moving average on the 16 kHz PDM mic stream. Three or more rhythmic peaks spaced `0.30–1.00 s` apart (`60–200 BPM`) set `Input::music_beat = true` with detected tempo.
- **Effect**: Idle pet puts on pixel headphones and dances on beat (`g.dance`, `Emote::Music`). Never triggers while asleep or face-down.
- **Done criteria**: Unit test feeds synthetic 120 BPM pulses -> triggers `music_beat`; steady noise or single clap does not.

### 28.4 USB-C Desk Dock Mode
- **Rule**: When `Input::charging` is true and no button is pressed for 30 s, the stick stays awake (never sleeps) in **Desk Dock Mode**: renders a clean top-corner digital clock + weather badge while the pet autonomously tinkers, codes, reads, or paints at a cozy desk.
- **Done criteria**: Unit test verifies `power_policy()` keeps screen on while charging and enters dock mode; simulator renders `dock` frame cleanly.

---

## Sprint 29: Pokéwalker, Critter Dex & Sky Rares

### 29.1 Pokéwalker Wild Encounters & Critter Dex
- **Rule**: Every 500 real steps (tracked in `g.walk_bank`) triggers a wild encounter from a 12-critter catalogue (e.g., *Firefly*, *Pixel Fox*, *Golden Crab*, *Stag Beetle*, *Moss Frog*, *Cloud Moth*, *Sand Gecko*, *Starfish*, *Red Panda*, *Paper Crane*, *Crystal Snail*, *Moon Owl*), weighted by time of day and season.
- **Interaction**: Pressing `A` during the 20 s encounter befriends the critter (recorded in a 16-bit `g.critters` bitmask + `g.critter_count`, saved in Save v13) and awards shells + a Hub diary event (`pet_critter`).
- **Hub**: Displays the **Critter Dex** grid (`X / 12 discovered`) on the pet's page.
- **Done criteria**: Unit test walks 500 steps -> encounter spawns -> pressing `A` unlocks critter in `g.critters`, persists across save/load, and renders in Hub tests.

### 29.2 Real Weather & Sky Rares
- **Rule**:
  - **Post-rain Rainbow**: When `Input::weather` transitions from Rain to Clear/Cloudy, a pixel rainbow arches across the island sky for 15 minutes (`g.rainbow_t`), lifting mood.
  - **Shooting Stars**: Between `22:00` and `04:00` on clear nights, periodic shooting stars streak across the sky; pressing `A` during a streak makes a wish (`+shells`, rare diary entry).
  - **Moon-Phase Visitors**: Full moon nights (`moon_phase == Full`) have a chance to spawn a friendly glowing Moon Spirit visitor on the beach.
- **Done criteria**: Unit tests verify rainbow transition, shooting-star wish window, and full-moon visitor spawn; simulator shows rainbow & shooting star frames.

---

## Sprint 30: Evolutions, Shiny & Collectible Encounter Cards

### 30.1 Personality-Driven Branching Evolutions
- **Rule**: At `Grown` and `Elder` stages, `evolution_form(g)` deterministically selects one of 5 visual archetypes from the Personality Tree (`tree.h`) without extra save bytes:
  - **Professor** (curious / studious / books) — pixel glasses & mortarboard/book
  - **Captain** (bold / travel / sea) — captain cap & compass
  - **Rockstar** (lively / music / guitar) — shades & star crest
  - **Astral** (night owl / stars / space) — glowing star halo
  - **Chef** (foodie / cozy / home) — chef toque & warm blush
- **Done criteria**: Unit tests verify 5 distinct Personality Trees map to all 5 forms; simulator renders all 5 forms cleanly.

### 30.2 1-in-64 Shiny Sparkle Variant
- **Rule**: Derived deterministically from `g.id` (`(g.id & 63) == 7`, i.e., 1-in-64 chance on hatch — zero save bytes needed).
- **Effect**: Inverted/golden shimmer palette accent + periodic animated pixel sparkles around the pet, plus a `Shiny` badge in `pet_json()` and Hub profile.
- **Done criteria**: Unit test checks ~1/64 distribution across 1,024 IDs, deterministic per ID, and distinct rendered pixels vs. non-shiny.

### 30.3 Collectible Encounter Cards (Hub)
- **Rule**: Hub automatically mints collectible retro pixel-framed cards from a pet's real history (VIP meetings, 7 Wonders, rare fish, Critter Dex catches, Shiny hatch, quantum university, space launch, weddings, Travel Radar discoveries).
- **Rarity tiers**: `Rare` (teal), `Epic` (coral), `Legendary` (gold foil border for Shiny, Space, Pope/Elon/Dalai Lama, 7 Wonders).
- **Endpoints**:
  - `GET /p/<slug>?tab=cards` (or `/p/<slug>/cards`): responsive card binder grid.
  - `GET /p/<slug>/card/<id>.svg`: standalone downloadable crisp pixel-framed SVG trading card.
- **Done criteria**: Server integration tests verify card generation from history, rarity classification, SVG download (`image/svg+xml`), and zero secret leakage.

---

## Sprint 31: Offline Beam, StreetPass & Pocket Travel Radar

### 31.1 ESP-NOW Offline Stick-to-Stick Beam
- **Hardware note**: M5StickC Plus2 has an IR TX LED (GPIO19) but no onboard IR RX; **ESP-NOW** provides bidirectional, zero-router offline communication between any two stock sticks (plus GPIO19 IR LED blinks as hardware feedback).
- **Core (`core/beam.h/.cpp`)**: Compact 48-byte versioned packet with CRC-16 and nonce replay guard supporting 4 modes:
  1. `Visit` (pet visits the other stick's island)
  2. `Gift` (trade a hat or shells)
  3. `Duel` (friendly 3-round Snowball / Dance-Off / RPS mini-duel)
  4. `CoHatch` (combine two pets' seeds to bless a special egg)
- **Device (`main/beam.cpp`)**: `Beam` menu item opens a 15 s ESP-NOW window, exchanges packets with any nearby beaming stick, and shuts the radio off automatically.
- **Done criteria**: Unit tests verify packet encode/decode, CRC rejection, replay guard, and all 4 beam outcomes.

### 31.2 BLE StreetPass Beacon
- **Rule**: While awake (and not charging-only muted), broadcasts a 12-byte non-connectable BLE manufacturer advertisement containing `(magic, pet_id_hash, species, stage, shiny_bit, short_name[5])` and passively scans for peers.
- **Effect**: Passing another M5PetStick logs a StreetPass encounter (rate-limited to 1 per peer per 6 hours), shows a brief greeting bubble, and queues a diary entry for the Hub.
- **Done criteria**: Pure C++ parser/encoder + dedupe ring buffer tested in `core/beam.cpp` (rejects malformed/duplicate beacons).

### 31.3 Pocket Travel Radar
- **Rule**: Pure C++ `core/radar.h/.cpp` maintains a privacy-safe ring buffer of hashed Wi-Fi BSSIDs (FNV-1a 32-bit hashes only; **never stores SSIDs or raw MAC addresses**).
- **Trigger**: When awake away from home Wi-Fi and a passive scan sees `>= 3` unseen BSSID hashes (capped at 2 discoveries per day, 2-hour cooldown), logs `"Explored a new neighborhood"` in the diary and awards shells + a Travel Radar card event.
- **Done criteria**: Unit tests verify privacy (hashes only), threshold (`<3` ignored, `>=3` triggers), repeat visit ignored, and daily cap enforced.

---

## Sprint 32: IR Magic Wand & Grove I2C Add-Ons

### 32.1 IR Magic Wand / Mischievous Prank
- **Rule**: New toy/action `Wand` in the Toy row. Pet waves a pixel magic wand with sparkles and fires a standard NEC 38 kHz IR burst via ESP-IDF RMT on `GPIO19` (configurable target code in Setup: default harmless TV Mute or LED strip toggle).
- **Done criteria**: Core test verifies `Wand` toy animation, fun gain, and `g.ir_fire` transient trigger; firmware builds with RMT TX on `GPIO19`.

### 32.2 Plug-and-Play Grove I2C Units (ENV III/IV & RFID/NFC)
- **Auto-detect on boot**: Probe Grove I2C (`GPIO32` SDA / `GPIO33` SCL) safely without blocking if nothing is connected.
- **ENV III / ENV IV (SHT30/SHT40 + QMP6988/BMP280)**: Feeds real room temperature (`°C`), humidity (`%`), and pressure (`hPa`) into `Input::room_temp_c` and `Input::pressure_drop`:
  - `< 17 °C`: pet puts on a scarf / shivers.
  - `> 28 °C`: pet fans himself / sweats.
  - Rapid pressure drop (`>= 3 hPa / 3 h`): pet opens an umbrella indoors ("storm coming!").
- **RFID / NFC Unit (MFRC522 / WS1850S)**: Reading any NFC tag UID hashes the UID deterministically (`core/nfc.h/.cpp`) into an Amiibo-style reward (rare food, secret hat, mystery flight ticket, or bonus shells), rate-limited to 1 tap per UID per day.
- **Done criteria**: Unit tests verify ENV thermal/pressure reactions and NFC UID deterministic reward mapping + daily cooldown.
