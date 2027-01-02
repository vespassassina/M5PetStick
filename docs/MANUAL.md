# Manual

A virtual pet on an M5StickC Plus2. He never dies. This page has the setup, then everything he and the Hub can do.

## Set up the stick

For a Cardputer ADV or StickS3 (untested) see [the setup guide](SETUP.md#cardputer-adv-and-sticks3).

You need an M5StickC Plus2, a USB-C cable that carries data, a computer with macOS or Linux, Git, Python 3 and [ESP-IDF 6.1](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/get-started/).

1. Get ESP-IDF, once.
2. Get the code.
3. Build and flash. Put your port in place of `PORT`.
4. Pick an egg with B, hatch it with A.

```
git clone -b v6.1.1 --recursive https://github.com/espressif/esp-idf.git ~/esp/esp-idf-v6.1.1
~/esp/esp-idf-v6.1.1/install.sh esp32
git clone https://github.com/vespassassina/M5PetStick.git
cd M5PetStick
. ~/esp/esp-idf-v6.1.1/export.sh
idf.py set-target esp32
idf.py build
idf.py -p PORT -b 460800 flash
```

The port is `/dev/cu.*serial*` on macOS, `/dev/ttyUSB*` or `/dev/ttyACM*` on Linux. To update: `git pull`, build, flash. The pet stays.

**Never run `erase-flash`.** The pet, the pictures and the Wi-Fi password live in that flash.

## Wi-Fi and your town

He lives without Wi-Fi. The clock and the weather need it.

1. Hold A for 3 s.
2. Scan the first code with your phone. It joins the stick.
3. Scan the second. It opens the setup page.
4. Pick your Wi-Fi (2.4 GHz only), type your town, Save.

No camera? Join the network `M5PetStick` with the password on the screen and open `http://172.29.71.1`.

With the Hub you can change the town from his Settings page too. The Wi-Fi name and password stay on the stick: a wrong one from far away would lose him.

## Set up the Hub

Optional. A page on your network with your pets, their diaries, pictures, settings and backups. It needs Docker on a machine that stays on. It speaks plain HTTP: keep it at home.

1. Build the server and the image. Commands are in the [setup guide](https://github.com/vespassassina/M5PetStick/blob/main/docs/SETUP.md).
2. In `server/`, make the folders and start it.
3. Open `http://HOST:8095`. Open Settings and type a password. **The first one typed is the password.**

```
mkdir -p data backups && sudo chown 1000:1000 data backups
docker compose up -d
```

## Pair the stick with the Hub

On the same network, and with its AgentChan field empty, the stick moves in by itself: when you save its setup page, at start, or within half an hour.

By hand:

1. On the Hub, add a pet.
2. On the stick, hold A for 3 s.
3. In the AgentChan field type `HOST:8095`, and the code under Desk code. Save.

## Claude on your computer

He keeps the Claude desktop app company. Bluetooth, with the stick on USB power.

1. Plug the stick into power.
2. Hold A for 3 s, open the setup page, set **Claude on your computer** to On.
3. In the Claude app: Help, Troubleshooting, Enable Developer Mode.
4. Developer, Open Hardware Buddy, Connect.
5. Type the code the stick shows.

A small spark stands top right while it is connected.

| What it does | How |
|---|---|
| Approve | Claude asks to run something. Press A to open it, then A allows once, B denies, C leaves it for the computer |
| Watch | Working: he sits at a laptop. Waiting for you: a sign with "!". Done: a hop and a tick |
| Look | The menu has a Claude screen: what it sent to show, and what it is doing |
| Character | Drop a pack on the Hardware Buddy window: up to 32 GIFs or words, 1.8 MB. It stays after a restart |

It can do nothing else to Claude. An ignored request goes back after 30 s.

## Buttons

A is the big one on the front. B is on the side. C is the bottom one, also the power button.

| Press | What happens |
|---|---|
| A | Answers what is in front of him: a Claude request, mail, a creature, a fish, a star. Else he listens |
| B | The tools: food, hand, toy. B again moves on, A goes in. Inside, B picks and A uses |
| C | The menu, in two levels. C moves, A goes in, then A does it |
| Hold B about 1 s, let go | Takes a picture |
| Hold B 3 s | Sets the clock: B changes, A next |
| Hold A 3 s | Setup: Wi-Fi, town, sound, brightness |
| Hold C 1 s, let go | Screen off. Held 6 s it cuts the power |
| Hold A and B, speak, let go before 3 s | Talk |
| Hold A and B 3 s | Calls the ship. The same again sends it away |

**The menu** (C) has two levels. C moves along the groups and A opens one. Then C moves and A does it. The arrow goes back. Nothing happens by itself: left alone for 3 seconds it closes.

| Group | Things |
|---|---|
| Home | House, Garden, Wardrobe, Album |
| Play | Play, Dance, Guitar, Kite, Paint, Ride, Fishing, Stars |
| Friends | Party, Date, Visit, Village, Claude |
| Travel | Boat, Fly, Trip, Rocket, Holiday |
| Town | School, Shop, Outing |

It shows only what he can do now: a baby has a few things, a grown one many. At sea or on a trip there is only the house, to call him home.

While a menu is open, the name of the picked item shows at the bottom of the screen. You can hide it (see Switches).

**Outings** have a menu of their own. C moves one on, B moves five on, A goes there. The arrow goes back, and left alone for 10 seconds it closes. In a place, A does something there, B or C comes home; after 18 seconds he comes home by himself.

| Open | Places |
|---|---|
| From the start | Park, aquarium, farmers' market, cinema |
| One more every 4 outings | Museum, botanical garden, bowling, campfire, hiking, sightseeing, planetarium, pool party, snorkelling, jazz club, snowboarding, balloon |
| The same, and only when grown | Italy, France, Japan, Spain, Hawaii, Egypt, Greece, Machu Picchu |

A locked place shows a padlock.

| Move | What happens |
|---|---|
| Tilt | He slides |
| Shake | He gets dizzy. Again and again, and he is cross |
| Shaken on and on, as in a pocket | The screen goes off and he holds nothing against you |
| Turn it face down | Quiet, screen off |
| Flick, when fishing | Casts and pulls |
| Clap, blow, play music | He answers |

In the album A is older, B is newer, C closes. At a Claude request A allows, B denies, C leaves it.

## Talking to him

Tap A, say one thing in English, tap A again. Five seconds at most. Or hold A and B while you speak, and let go before 3 s. It needs the Hub, and speech set up on it.

| Say | He |
|---|---|
| sleep, nap, bed, night | Naps, if he is tired |
| feed, eat, food, apple, hungry | Eats |
| dance | Dances |
| play, ball | Plays ball |
| guitar, tune, song, sing, music | Plays a tune on the guitar: yours, if you sent one. Heard if sound is on |
| Paris, Rome, Pisa | Flies there |
| cave, explore | Goes exploring |
| pet, love, cuddle, hug, good | Is petted |
| hello, hi | Says hello |
| friend | Calls StackChan |

He shows what he did. These words work at once and cost nothing.

The guitar waits until he is a pupil, about 20 days old, and until he is neither stuffed nor worn out.

**Make him a thing.** Say "make me a red hat", "draw him a blue ball" or "make a small table". Start with make, draw, build, knit, sew or craft, then "a", "an" or "some". He shows "drawing...", the AI draws it and he gets it: something for his head, a toy or furniture. It can take half a minute. With the AI off or at its limit, only simple shapes: hat, cap, beanie, crown, ball, kite, star, toy, table, lamp, chair. He keeps 32 made things; the next one replaces the oldest.

**Other words** go to the AI, if you turned it on (see AI). It may pick one of the things above (not StackChan) and answer in up to 16 characters. Your words, as text, go to that provider; the sound does not. Each is one small call within your daily limits, and a paid service charges you.

With the AI off, at its limit or unsure, the words come back with a "?". "heard nothing": speak closer. "no speech set" or "speech is down": look at the Speech page.

**Speech page.** On the Hub, Settings, AI & voice. Press **Save and test**.

| Choice | What happens to your voice |
|---|---|
| Off | Nothing is turned into text |
| Parakeet on this server | It goes to a second container next to the Hub. It stays on your machine. About 750 MB of memory, 500 MB to download once. [Setup](https://github.com/vespassassina/M5PetStick/blob/main/docs/SETUP.md#voice) |
| My own endpoint | It goes to the address you type: an OpenAI-style `/v1/audio/transcriptions`, with a key and a model if it wants them. A paid service charges you |

The Hub keeps no recording. The key is not shown again.

## Growing up

One day of yours is three months of his. He is a baby, then a toddler, pupil, teen, grown and elder. The menu grows with him: a baby has a few things, a grown one many.

What you do together shows. Praise him while he does something you like and he does it more. Cooking, fishing and sailing get better with use. When he is grown he turns out an explorer or a homebody.

His body shows how he is kept, and drifts back with time. A baby does not change. His pictures at each age are on the Life tab.

## What he does

- **Wants**: food, a hand, a toy. The tools at the top of the screen answer them.
- **Out and about**: fishing, school, parties, trips, space, holidays, visits, rides.
- **Games**: Catch, Hop, Runner.
- **Together**: with a friend or family there, the ball goes back and forth,
  toys are shared, they dance, and on the guitar he plays while the friend sings.
  Blow and both chase the gust. Now and then they start a game themselves.
  They come on outings too, and fly kites, fish, stargaze and paint beside him.
- **Parties**: up to three friends come, the closest ones, and the family. They
  dance in a line, sing together, then pass a ball round.
- **Outings**: 24 places. Town, then Outing (see below).
- **Caves**: say "cave" and he goes exploring.
- **Creatures**: walk with the stick. Every 500 steps one may show up: press A. There are twelve.
- **Shells**: caring, games, lessons, fishing and walking earn them. Spend them in the shop, put things on in the wardrobe.
- **Sky**: a rainbow after rain, a shooting star to wish on.
- **Desk**: on a USB dock he shows the time.
- **Add-ons**, on the Grove port: an ENV III or IV sensor, an RFID2 reader whose tags give treats and shells.
- **Home**: a house that grows, a shop, a wardrobe, a garden.
- **Pictures**: hold B. He takes his own too. There is room for 48.
- **Tunes**: paste a ringtone (RTTTL) on the setup page, or send one from his settings on the Hub, under Music. He plays it on the guitar.
- **Your sky**: weather, night and day, seasons and moon of your town.

## Feasts

He gets ready for them, one thing a day: indoors, outdoors, the lighthouse and the town. It needs the date: set up Wi-Fi.

| Day | Who comes |
|---|---|
| 14 February | A dove with a card |
| 20 to 31 March | Nobody: spring decorations, no present |
| Easter Sunday | The Easter bunny, in the morning until noon |
| 31 October | Little ghosts: trick or treat |
| 28 November | A scarecrow that waves |
| 6 December | Saint Nicholas |
| 25 December | Santa |
| 31 December | Nobody: fireworks at 20:00 |
| 6 January | The Befana |
| Your birthday | Friends and a cake (set your birthday first) |

- **Easter eggs**: five lie on the island that day. Tilt to walk him over them; all five earn 10 shells.
- **The evening before** (Halloween: that evening), 18:00 to 21:00, the visitor is there. Press the front button to say hello: a present, sweets and 15 shells.
- **Missed it?** The present is there in the morning, with what they left behind.
- Your birthday comes before any other feast that falls on the same days.
- One present a feast a year. He still goes to sleep at 21:00.

## His feelings

He tells you with his face and a bubble. There are no bars on the stick.

| He is | Because | What helps |
|---|---|---|
| Hungry | He has not eaten | Food |
| Tired | He has been up long | Pat him: he goes to bed |
| Bored | Nothing to do | Play |
| Cross | Shaken or bumped over and over, or food he hates | A pat, or time. He will not play |
| Lonely | Too long without you | Pat, play, feed |
| Sad | Left lonely or starving so long that he loves you less | The same, many times. Favourites count more |

When he loves you less he no longer runs to greet you. It always comes back.

## Switches

Both are on at first. Change them on the stick's setup page or on his Settings page in the Hub.

| Switch | Off means |
|---|---|
| Bad moods | Never cross, sad or lonely. Nothing builds up. He still gets hungry, tired and bored |
| Menu names | No name at the bottom of an open menu |

## The Hub

| Where | What is there |
|---|---|
| Front | All your pets, this manual, Settings |
| His page | Tabs: Diary, Photos, Life, Tree. The ? lists what he knows |
| His website | A home page he arranges to his own taste, with his art, photos, film, song and diary. Open it from the **Website** tab; redecorate it from his settings |
| His settings (the cog on his page) | General: name, look, visibility, screen, sound, weather, town, Claude, bad moods, menu names. Then Music, Messages, Maker, Stick & backup |
| His Life tab | How he is now, loneliness and love for you included. Days on the Hub, moments this week, pictures, places. Graphs of the last 14 days |
| Settings (on the front) | General: password, your birthday, public link, new sticks. AI & voice, Channels, Server |

**Maker.** Ask for new clothes, a toy, furniture, a place or a surprise, and pick one of three. It works without AI. With it, the surprise is invented for him.

**AI.** It writes up his life and adds moments to the Life tab, invents the Maker's surprise, and answers spoken words he does not know. Off until you turn it on, under Settings, AI & voice: Anthropic, or an OpenAI-style address such as a local model. Set a daily limit for each pet and for all. A paid service charges you.

**What was said.** The same page lists the last 100 lines of each pet: what was heard, what he was told to do, what the AI was asked and what it answered. Text only. It stays on your Hub, backups included.

**His look.** All pets start the same. When he grows he picks his own colours, banner and motto, from what he likes to do. On his settings you can pick a look, or hand the choice back.

**Messages.** On his settings, under Messages, pick Telegram, ntfy, email or Discord, press Test, tick what you want to hear. At most three a day, none from 22:00 to 08:00.

**Backups.** One a night in `server/backups`, seven kept. Put it on another disk.

## If it goes wrong

| What you see | Try |
|---|---|
| No serial port | Another cable, the CH9102 driver, the `dialout` group on Linux |
| Flash fails to connect | Add `-b 115200` |
| The stick will not join Wi-Fi | 2.4 GHz only. Type the password again |
| The Hub does not find the stick | Same network, UDP 8095 open, empty AgentChan field. Else pair by hand |
| The container stops at start | `docker logs petstick`. Usually `data` does not belong to user 1000 |
| Claude does not connect | USB power, Developer Mode on, Forget in the app and pair again |
