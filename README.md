# M5PetStick

**A virtual pet with a very interesting life.**

Lives on a pixel island inside an M5StickC Plus2, a small stick with a screen, three buttons and a speaker. It never dies.

<p align="center"><img src="docs/img/island.png" width="720" alt="Scenes from his life on the island"></p>

He gets hungry, tired, bored and lonely, and he tells you. He grows up with you (1 human day = 3 pet months), goes to school, makes friends, travels the world, builds robots, goes to concerts, and has a life of his own. He also knows you are watching.

No app, no account, no cloud. The stick is the whole game. Wi-Fi, a Hub at home, AI and [AgentChan](#with-ai) are there if you want them. Free and open source, GPL v2.

This page does not tell you everything. Finding out is half the fun.

**[Five ways to play](#five-ways-to-play)** · **[The Hub](#the-hub)** · **[What he does](#what-he-does)** · **[Buttons](#buttons)** · **[How to](#how-to)** · **[Install](#install)** · **[Develop](#develop)**

## Five ways to play

Each level adds to the one before. Stop where you like.

| Level | You need | You get |
|---|---|---|
| **1. The stick** | The stick and a cable to flash it | The whole pet: his life, outings, games, rides, a shop, pictures. You set the clock by hand |
| **2. On Wi-Fi** | A 2.4 GHz network | The sky of your town: weather, time, sun, seasons and moon |
| **3. With the Hub** | A machine at home with Docker | A page for each pet: Diary, Photos, Life, Tree. Maker, settings, history, backups, messages to your phone, voice |
| **4. AI in the Hub** | An Anthropic key, or a model at an OpenAI-style address | He writes up his life and adds moments to it, and the Maker can invent a surprise. With a daily cost limit |
| **5. AgentChan** | An [AgentChan](#with-ai) server | It sends him messages, hears what you say to him, and can feed him, play with him and send him places |

## The Hub

A small server in one Docker container, for your home network. It is optional.

| | |
|---|---|
| Front | All your pets on one page. Each is fully apart from the others. A manual |
| Diary | One page for each pet. Every day he writes about it, with his pictures |
| Photos | His album, by adventures, friends and discoveries, with a slideshow |
| Life and Tree | How he is, with graphs of how lonely he was and how much he loves you. How he grew, who came before |
| Maker | Ask for new clothes, toys, furniture, places or a surprise |
| Telling you | He writes to you on Telegram, ntfy, email or Discord. Off until you set it up |
| Settings | His look, screen, sound, town, moods and menu names, history, and a backup every night |

A stick on the same network finds it and moves in by itself.

```bash
cd server
cargo build --release          # for a Linux host: cargo zigbuild --release --target x86_64-unknown-linux-musl
```

`scripts/deploy.sh` builds the image, pushes it to your registry and starts it with `server/compose.yml` on port 8095. Its settings are listed at its top. No registry? The [setup guide](docs/SETUP.md#2-the-hub-optional) does it by hand.

Then:

1. Open `http://<your host>:8095`. Open Settings and type a password. **The first one typed is the password**, so do it at once.
2. A stick on the same network with an empty AgentChan field moves in by itself: when you save its setup page, at start, or within half an hour on the island. Turn this off in Settings, General.
3. A stick that can not be found (another network, or Docker on a Mac or Windows): on the Hub, add a pet, then type `<your host>:8095` in the AgentChan field and the code under Desk code.

**Backups.** One full backup a night goes to `server/backups`, and seven are kept. Put that folder on another disk (`PETSTICK_BACKUPS`). Channel keys are not in them.

It speaks plain HTTP, and it uses the host's network to hear sticks (TCP 8095, UDP 8095). Keep it at home.

### With AI

Off until you turn it on, in Settings, AI & voice. Pick Anthropic, or an OpenAI-style address such as a local model. Set a daily limit for each pet and one for all. A paid service charges you.

AgentChan is paired on the same page. Choose which pets hear it. What it sends arrives on the stick as mail. A stick without a Hub can pair with AgentChan directly.

### Voice

Tap A, say one thing in English, tap A again. Or hold A and B while you speak. "dance", "eat", "sleep". With the AI on, other words go to it and he may act on them. It needs the Hub and speech set up: Parakeet in a second container, or your own endpoint. See the [setup guide](docs/SETUP.md#voice).

## What he does

- **He has a home** that gets better as he grows, and keeps what he finds.
- **He lives under your sky**: your weather, your time, night and day, the seasons.
- **He grows** through several ages, into what you two did together. There is more than one kind of egg.
- **He has tastes and odd habits** of his own. Praise him while he does something you like, and he does it more.
- **He keeps busy**: hobbies, games, friends, parties, school. More opens as he grows.
- **He goes places.** Some come back as a postcard.
- **He has a life.** What happens later, you will see.
- **He sees you**: he waves, knocks on the glass, peeks.
- **He takes pictures**, and so can you.
- **He notices the stick.** Shake it, turn it over, clap, play music near it.
- **Walk with him** and you find shells and wild creatures. There are twelve.
- **He shops** with his shells: hats, clothes, things for home and garden.
- **He talks** in beeps and sweeps, hearts, tears, sunglasses and a few words over his head. He speaks when you do something, and keeps quiet when you do not.
- **Touch him** and the picture comes close. Throw him food or a toy and he runs for it. Too many snacks and he is stuffed. Tilt the stick and he slides.
- **He can keep the [Claude](#keep-claude-company) desktop app company.**

## Buttons

**A** is the big one on the front. **B** is on the side. **C** is the bottom one, also the power button.

| Do | Get |
|---|---|
| A | Answers what is in front of him: a Claude request, mail, a creature, a fish, a star. Else he listens |
| B | The tools: food, hand, toy. B again moves on, A goes in. Inside, B picks and A uses |
| C | The menu, in two levels. C moves, A goes in, then A does it |
| Hold B about 1 s, let go | Takes a picture |
| Hold B 3 s | Sets the clock: B changes, A next |
| Hold A 3 s | Setup: Wi-Fi, town, sound, brightness |
| Hold C 1 s, let go | Screen off. Holding it 6 s cuts the power |
| Hold A and B, speak, let go before 3 s | Talk |
| Hold A and B 3 s | Calls the ship. The same again sends it away |
| Tilt | He slides |
| Shake | He gets dizzy |
| Face down | Quiet, screen off |

**The tools** answer hunger, loneliness and boredom. He likes some things more than others.

**The menu** (C) has two levels. C moves along the groups and A opens one. Then C moves and A does it. The arrow goes back. Nothing happens by itself: left alone for 3 seconds it closes.

| Group | Things |
|---|---|
| Home | House, Garden, Wardrobe, Album |
| Play | Play, Dance, Guitar, Kite, Paint, Ride, Fishing, Stars |
| Friends | Party, Date, Visit, Village, Claude |
| Travel | Boat, Fly, Trip, Rocket, Holiday |
| Town | School, Shop, Outing |

It shows only what he can do now: a baby has a few things, a grown one many. At sea or on a trip there is only the house, to call him home.

## How to

### Start

B picks an egg. A hatches it.

### Set up Wi-Fi and your town

1. Hold A 3 s.
2. Scan the first code with your phone. It joins the stick.
3. Scan the second. It opens the page.
4. Pick your Wi-Fi, type your town, Save.

No camera? Join the network `M5PetStick` with the password on the screen, and open `http://172.29.71.1`.

The Wi-Fi must be 2.4 GHz. Its password is stored unencrypted on the stick; the page never shows it again. He lives fine without Wi-Fi: only the weather and the clock need it.

### Take a picture and keep it

1. Hold B about a second and let go.
2. To look: open the menu, then Home, then Album. A is older, B is newer, C closes.
3. To save or send: hold A 3 s, open the setup page, tap the picture.

He takes his own too. There is room for 48. When it is full his oldest goes first. He never writes over yours. With a Hub, his pictures go there too. Without one, the stick sends no picture anywhere by itself.

### Teach him a tune

1. Hold A for 3 s and open the setup page.
2. Paste a ringtone text (RTTTL) under Guitar tune. Save.
3. When he is old enough, pick Play, then Guitar, in the menu. He plays yours.

With a Hub: on his page open **Settings**. Paste the text or choose a `.rtttl` file, press the play button to hear it in the browser, then **Teach him**.

### Keep Claude company

He sits at a laptop while the Claude desktop app works, and puts up a sign when it waits for you. Bluetooth, on USB power only.

1. Setup page: Claude on your computer, On.
2. Claude app: Help, Troubleshooting, Enable Developer Mode. Then Developer, Open Hardware Buddy, Connect.
3. Type the code the stick shows.

### Add-ons

Plug into the Grove port, both optional: an ENV III or IV sensor (he feels the room), an RFID2 reader (tags give him things).

## Install

Step by step, for the stick and the Hub: the [setup guide](docs/SETUP.md). Coding agents: [AGENTS.md](AGENTS.md).

You need an M5StickC Plus2, a USB-C cable and [ESP-IDF 6.1](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/get-started/). There is no ready-made binary.

```bash
git clone https://github.com/vespassassina/M5PetStick.git
cd M5PetStick
. ~/esp/esp-idf-v6.1.1/export.sh
idf.py set-target esp32
idf.py build
idf.py -p <port> -b 460800 flash
```

**Cardputer ADV or StickS3** (untested: nobody has run it on one yet):

```bash
idf.py -B build_s3 -D IDF_TARGET=esp32s3 -D SDKCONFIG=build_s3/sdkconfig build
```

```bash
idf.py -B build_s3 -p <port> flash
```

Update the same way. **Do not run `erase-flash`**: the pet, the pictures and the Wi-Fi live there.

## Develop

| | |
|---|---|
| `git config core.hooksPath .githooks` | Once per clone: tests before each commit |
| `test/run.sh` | Tests, on the computer, in seconds |
| `sim/run.sh` | Draws every scene into `sim/out/` |
| `python3 sim/page.py` | The setup page at http://localhost:8765 |
| `cd server && cargo test` | The server's tests |

| | |
|---|---|
| `core/` | The pet and all drawing. Plain C++, no hardware |
| `main/` | The stick: screen, buttons, sound, Wi-Fi, flash |
| `server/` | The Hub, in Rust |
| `docs/` | [Spec](docs/SPEC.md), [design](docs/DESIGN.md), [plan](docs/PLAN.md), [decisions](docs/DECISIONS.md) |

## Credits and licence

Weather and town search: [Open-Meteo](https://open-meteo.com), CC BY 4.0.

[GPL v2](LICENSE). An independent project, not made by M5Stack or Anthropic.
