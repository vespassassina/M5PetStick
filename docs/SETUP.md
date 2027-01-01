# Setup guide

From a new stick to a pet on the desk. Part 1 is all you need. Part 2, the Hub, is optional.

Coding agents: read [AGENTS.md](../AGENTS.md) first.

## What you need

| | |
|---|---|
| M5StickC Plus2 | Not the Plus or the older StickC |
| or Cardputer ADV, StickS3 | Builds, not yet run on a device: [details](specs/cardputer_adv.md) |
| USB-C cable | One that carries data |
| A computer | macOS or Linux. The commands below assume a Unix shell |
| Git, Python 3, a C++17 compiler | On macOS: `xcode-select --install` |
| [ESP-IDF 6.1](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/get-started/) | Tested with 6.1.1 |

## 1. The stick

### Get ESP-IDF, once

```bash
git clone -b v6.1.1 --recursive https://github.com/espressif/esp-idf.git ~/esp/esp-idf-v6.1.1
```

```bash
~/esp/esp-idf-v6.1.1/install.sh esp32
```

### Get the code

```bash
git clone https://github.com/vespassassina/M5PetStick.git
```

```bash
cd M5PetStick
```

### Build

In each new terminal, load ESP-IDF first.

```bash
. ~/esp/esp-idf-v6.1.1/export.sh
```

```bash
idf.py set-target esp32
```

```bash
idf.py build
```

`set-target` is needed once. It rewrites `sdkconfig` from `sdkconfig.defaults`.

### Find the port

Plug the stick in, then:

```bash
ls /dev/cu.*serial*          # macOS
```

```bash
ls /dev/ttyUSB* /dev/ttyACM* # Linux
```

No port? Try another cable. Then install the CH9102 USB driver from [M5Stack](https://docs.m5stack.com/en/download). On Linux, add yourself to the `dialout` group (`uucp` on some distributions) and log in again.

### Flash

Put your port in place of `PORT`.

```bash
idf.py -p PORT -b 460800 flash
```

The screen shows three eggs. B picks one, A hatches it.

**Never run `erase-flash`.** The pet, the pictures and the Wi-Fi password live in that flash.

### Wi-Fi and your town

He lives without Wi-Fi. The clock and the weather need it.

1. Hold A for 3 s.
2. Scan the first code with your phone. It joins the stick.
3. Scan the second. It opens the setup page.
4. Pick your Wi-Fi (2.4 GHz only), type your town, Save.

No camera? Join the network `M5PetStick` with the password on the screen and open `http://172.29.71.1`.

### Update

```bash
git pull
```

```bash
. ~/esp/esp-idf-v6.1.1/export.sh && idf.py build && idf.py -p PORT -b 460800 flash
```

The pet stays. A newer save can not be read by older firmware, so do not go back.

### Cardputer ADV and StickS3

Untested. Use these two commands instead of `set-target`, `build` and `flash`.
One build serves both. Controls: [the spec](specs/cardputer_adv.md).

```bash
idf.py -B build_s3 -D IDF_TARGET=esp32s3 -D SDKCONFIG=build_s3/sdkconfig build
```

```bash
idf.py -B build_s3 -p PORT flash
```

## 2. The Hub (optional)

A page on your network with your pets, their diaries and pictures, settings and backups. It needs Docker on a machine that stays on. A Linux host finds sticks by itself. Docker on macOS or Windows can not hear them: pair by hand, below.

It speaks plain HTTP. Keep it at home. Do not expose it to the internet.

### Build the image

On the build machine you need [Rust](https://rustup.rs), [Zig](https://ziglang.org/download/) and Docker or Podman (swap `docker` for `podman`). The commands are for an x86_64 host. For an ARM host use `aarch64-unknown-linux-musl` and `--platform linux/arm64`.

```bash
rustup target add x86_64-unknown-linux-musl && cargo install cargo-zigbuild
```

```bash
cd server
```

```bash
cargo zigbuild --release --target x86_64-unknown-linux-musl
```

```bash
docker build --platform linux/amd64 -f Dockerfile -t petstick:latest target/x86_64-unknown-linux-musl/release
```

### Run it

On the machine that built the image, still in `server/`:

```bash
mkdir -p data backups && sudo chown 1000:1000 data backups
```

```bash
docker compose up -d
```

For another host, send the image and `compose.yml` over, then run the two commands above there.

```bash
docker save petstick:latest | ssh USER@HOST docker load
```

```bash
scp compose.yml USER@HOST:
```

If you have your own registry, `sh scripts/deploy.sh` does all of this and rolls back when the new version is not healthy. Its settings are listed at its top and go in `scripts/deploy.env`, which git ignores.

Settings, as environment variables next to `compose.yml`:

| Variable | Default | |
|---|---|---|
| `PETSTICK_IMAGE` | `petstick:latest` | Image to run |
| `PETSTICK_PORT` | `8095` | Web and stick port. Sticks always search on UDP 8095 |
| `TZ` | `Europe/Rome` | Time zone |
| `PETSTICK_BACKUPS` | `./backups` | Nightly backups, seven kept. Use another disk |

### First visit

1. Open `http://HOST:8095`.
2. Open Settings and type a password. **The first one typed is the password.** Do it at once.

### Pair the stick

On the same network, and with its AgentChan field empty, the stick moves in by itself: when you save its setup page, at start, or within half an hour on the island.

By hand, if it can not be found:

1. On the Hub, add a pet.
2. On the stick, open setup (hold A 3 s).
3. In the AgentChan field type `HOST:8095`, and the code under Desk code. Save.

### Let him write to you

Off until you add a way. In the pet's settings open **Messages**, pick one, press **Test**, and tick what you want to hear.

| Way | What you need |
|---|---|
| Telegram | A bot from [BotFather](https://t.me/BotFather), one for each pet. Paste its token, then press Start in the chat. The bot answers with a code: type it on the same page |
| ntfy | The ntfy app. Subscribe to the topic the Hub makes. On ntfy.sh anyone who knows the topic can read it |
| Email | A mail account. Type it once in **Settings**, Channels |
| Discord | A webhook of a channel. All in that channel see it |

At most three messages a day for each chat, none from 22:00 to 08:00. On Telegram you can write `how are you`, `picture`, `where are you`, `come home`, `hush`.

Keys are never shown again and are not in backups. After a lost disk, Settings lists what to type again.

### AI

Optional. In Settings, AI & voice, turn it on, pick Anthropic or an OpenAI-style address (a local model works), paste the key if it needs one, and set the daily limits. It writes up his life on the Life tab and invents the Maker's surprise. A paid service charges you.

## Voice

Optional. Tap A on the stick, say "sleep" or "dance", tap A again. The Hub turns the sound into text with one of two things, picked in Settings, AI & voice: your own OpenAI-style endpoint, or Parakeet (English) in a second container.

For Parakeet, copy `server/stt` to the Hub's host and, in that folder:

```bash
docker compose up -d --build
```

The first build downloads the model, 477 MB, and checks it. It listens on `127.0.0.1:8096`, so only that computer reaches it. It takes about 750 MB of memory (`mem_limit` 1.5 GB), 900 MB of disk, and two processor threads, `STT_THREADS` to change. Then choose **Parakeet on this server** and press **Save and test**.

## If it goes wrong

| What you see | Try |
|---|---|
| No serial port | Another cable, the CH9102 driver, `dialout` on Linux |
| Flash fails to connect | Lower the speed: `-b 115200` |
| `idf.py: command not found` | Load `export.sh` in this terminal |
| The stick will not join Wi-Fi | 2.4 GHz only. Open setup and type the password again |
| The Hub does not find the stick | Same network, UDP 8095 open, empty AgentChan field. Else pair by hand |
| The container stops at start | `docker logs petstick`. Usually `data` does not belong to user 1000 |
| Build fails after switching ESP-IDF | `idf.py fullclean`, then build. This cleans the computer, not the stick |
