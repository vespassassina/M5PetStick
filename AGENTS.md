# M5PetStick: notes for coding agents

A virtual pet for the M5StickC Plus2, and an optional home server, the Hub. To set up and run: [docs/SETUP.md](docs/SETUP.md).

## Layout

| | |
|---|---|
| `core/` | The pet and all drawing. Plain C++17, no hardware, tested on the computer |
| `main/` | The stick: screen (240x135), buttons, sound, Wi-Fi, flash |
| `sim/` | Draws the scenes on the computer |
| `test/` | Tests for `core/` |
| `server/` | The Hub, in Rust |
| `design/` | Theme of the web pages |
| `docs/` | [Spec](docs/SPEC.md), [design](docs/DESIGN.md), [plan](docs/PLAN.md), [decisions](docs/DECISIONS.md) |

## Commands

| | |
|---|---|
| `git config core.hooksPath .githooks` | Once per clone |
| `sh test/run.sh` | Core tests, seconds, no hardware |
| `sh sim/run.sh` | Screenshots in `sim/out/`, contact sheet `sheet.png` |
| `cd server && cargo test -j 2` | Server tests |
| `cd server/stt && python3 -B test_serve.py` | Speech sidecar tests |
| `. ~/esp/esp-idf-v6.1.1/export.sh && idf.py build` | Firmware |

## Rules

- **Never erase the flash or NVS** (`erase-flash`, `erase_flash`, `nvs_flash_erase` on user data). The owner's pet lives there.
- Flash or deploy only when the owner asks.
- Keep hardware out of `core/`. Behaviour goes there, with a failing test first.
- A new `core/*.cpp` file must be added to `SRCS` in `main/CMakeLists.txt`.
- Changing what is saved: bump the save version in `core/save.cpp`, keep old saves loading, test it.
- Do not move the `nvs` or `photos` partitions in `partitions.csv`.
- A change on screen is checked with `sim/run.sh`. Look at the pictures.
- Never commit secrets, addresses of your network or `scripts/deploy.env`. This repository is public.
- Never skip a failing test or commit with `--no-verify`.
- Record decisions in `docs/DECISIONS.md`, newest first, in the same commit.
- Licence: GPL v2.
