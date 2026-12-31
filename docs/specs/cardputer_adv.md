# Cardputer-Adv Port & Plus2 Ecosystem (Sprint 33)

Target hardware: **M5Stack Cardputer-Adv (`K132-ADV`)** — ESP32-S3FN8 (8 MB Flash, Wi-Fi + BLE 5), **240×135 ST7789V2 IPS LCD** (identical resolution to M5StickC Plus2), 56-key **TCA8418** keyboard, **ES8311** hi-fi audio codec + precision MEMS mic + 1 W speaker + 3.5 mm jack, **BMI270** 6-axis IMU, MicroSD slot, IR emitter, Grove I2C, and 1750 mAh battery with magnetic back.

---

## 33.1 Dual-Board Architecture (Zero `core/` Fork)
- Because Cardputer-Adv has the exact same `240 × 135` RGB565 framebuffer as M5StickC Plus2, **100% of `core/` runs unchanged**.
- Add Kconfig board selection (`CONFIG_PETSTICK_BOARD_PLUS2` default vs. `CONFIG_PETSTICK_BOARD_CARDPUTER_ADV`) with a clean HAL split (`main/board_plus2.cpp` vs. `main/board_cardputer.cpp`).
- **Done criteria**: Both `idf.py -D IDF_TARGET=esp32 build` (Plus2) and `idf.py -D IDF_TARGET=esp32s3 -D SDKCONFIG_DEFAULTS=sdkconfig.cardputer_adv build` (Cardputer-Adv) compile cleanly from the same repository.

## 33.2 56-Key Keyboard (`TCA8418`)
- **Direct controls**:
  - Arrow keys / `WASD` for 4-way movement in caves, village, and mini-games.
  - `Enter` = `A`, `Tab`/`Esc` = `B`, `Fn+Esc` = `C` (Menu/Back).
  - 1-key shortcuts on island: `F` (Feed), `P` (Pet/Play), `H` (Home), `T` (Travel), `C` (Critter Dex), `Space` hold (Push-to-Talk).
- **On-device chat & setup**:
  - Pressing `/` or typing opens a bottom-bar prompt to **chat directly with your pet** (offline keyword reactions + Animalese; online forwarded to Hub AI / AgentChan).
  - Enter Wi-Fi SSID/password, rename pet, write custom postcards, and compose guitar tunes directly on the keyboard without a phone.
- **Typing mini-game**: Fast-typing challenge when the pet is coding a website or studying at quantum university (`+shells`, `+skill`).
- **Done criteria**: Pure C++ keyboard input mapper + chat prompt + typing mini-game tested in `core/` (`test/test.cpp`).

## 33.3 Hi-Fi Audio (`ES8311` + 1 W Speaker + MEMS Mic + 3.5 mm Jack)
- **Two-Way Voice (Level 5)**: Hold `Space` → stream 16 kHz PCM from the MEMS mic over Hub WebSocket → Hub / AgentChan streams spoken character TTS audio back to the ES8311 speaker (or 3.5 mm headphones).
- **Polyphonic Synth & Formant Animalese**: Upgrade audio renderer on S3 to 16-bit PCM mixing (multi-voice chiptune guitar chords, rain/ocean ambience, smooth formant Animalese).
- **Pet Radio (MicroSD)**: Play WAV/MP3 files from `/sdcard/music/` while the pet wears headphones and dances on beat.
- **Done criteria**: Pure C++ PCM mixer & formant Animalese tested in `core/`; ES8311 I2S driver compiles for `esp32s3`.

## 33.4 MicroSD Storage
- Auto-mount `/sdcard` if inserted (graceful fallback to NVS/flash if absent).
- Store unlimited pixel postcards/screenshots (`/sdcard/photos/`), automatic daily save backups (`/sdcard/saves/`), and custom mod packs (`/sdcard/mods/` for extra hats, tunes, or places).
- **Done criteria**: Pure C++ mod-pack JSON parser tested with hostile/oversized input caps; SD backup/restore never touches NVS if SD fails.

## 33.5 Magnetic Companion & Plus2 ↔ Cardputer-Adv "Pokéwalker" Transfer
- **Fridge / Desk Companion Mode**: Uses the 1750 mAh battery for long awake Desk/Clock/Weather/Notification ticker sessions.
- **ESP-NOW Pet Transfer**:
  - From Cardputer-Adv (Home Base), select `Send to Stick` → transfers the full serialized save over ESP-NOW to your M5StickC Plus2 (putting Cardputer into "Out on a walk" sleep card).
  - Go for a walk with the tiny Plus2 (collecting steps, wild Critter Dex encounters, and Travel Radar spots).
  - On return, select `Return to Cardputer` → syncs the updated save, steps, critters, and diary back to Cardputer-Adv with CRC verification and rollback safety (never deletes source until destination ACKs!).
- **Done criteria**: Pure C++ chunked transfer state machine with CRC-32 and atomic ACK tested in `core/beam.cpp` (simulated packet loss and mid-transfer abort never lose the pet).
