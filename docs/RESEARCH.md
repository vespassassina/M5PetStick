# Digital pets: what works (2026-12-29)

Question: what makes a pet on a 240x135 stick worth picking up every day?

Marked † = page opened and read. The rest comes from search summaries, so treat it as medium confidence.

## Similar pets

| Pet | Take | Leave |
|---|---|---|
| [Tamagotchi Paradise](https://www.engadget.com/gaming/tamagotchi-paradise-trades-stressful-virtual-pet-parenting-for-nature-and-tranquility-130049511.html) † | Forgiving care, needs as icons, a field where raised pets live | No naming, slow unlocks, one active pet |
| [Digimon V-pet](https://humulos.com/digimon/dmc) | How you raise it decides what it becomes | Hidden rules, death |
| [Pokéwalker](https://bulbapedia.bulbagarden.net/wiki/Pok%C3%A9Walker) | Steps turn into finds | No care at all |
| [Evangelion Tamagotchi, same stick](https://github.com/LeandroSummo/neon-genesis-evangelion-tamagotchi) † | Deep sleep, offline decay capped at 48 h | Nine mini-games in tabs. No licence: do not copy code |
| [Pixel Pets, same stick](https://github.com/marceld23/Pixel-Pets) † | Throw a treat to another device by wrist flick (ESP-NOW) | Its stick pet is also called Pip |

## Different pets

| Pet | Take | Leave |
|---|---|---|
| [Flipper dolphin](https://docs.flipper.net/zero/basics/dolphin) | Mood from use, daily cap on progress | Levels as the point |
| [Pwnagotchi](https://pwnagotchi.ai/intro) | Bored when idle, happy to meet its kind | Network attacks |
| [Creatures](https://en.wikipedia.org/wiki/Creatures_(video_game_series)) | Behaviour from drives; it learns what you reward | Full simulation |
| [Casio Moflin](https://www.fastcompany.com/91431412/casio-moflin-ai-pet-review) | Personality forms over weeks | Change nobody can see |
| [Neko Atsume](https://eprints.whiterose.ac.uk/id/document/1238777) | Short visits, something happened while you were away | Shop and currency |
| [Finch](https://www.deconstructoroffun.com/blog/x0hd2ssr80y5n7gv0w967pg7hwd7tl) | No guilt; the pet leaves and returns with a story | Self-help tasks |
| [claude-desktop-buddy](https://github.com/anthropics/claude-desktop-buddy) † | Pet shows Claude's state over BLE | Reference is for the older Plus stick |

## What it says

1. Short visits with a small surprise beat long play. High confidence: three independent products.
2. How you treat it must visibly change it. High.
3. Going places with it is one thing a phone pet does badly and a stick does well. Medium: our judgement.
4. Death is contested. It makes some people care more and [others, children above all, feel bad](https://pmc.ncbi.nlm.nih.gov/articles/PMC12427423). We leave it out.

Counter-evidence: Digimon still sells on risk and death. A pet with no stakes can get dull. Our answer is curiosity: what will it find, what will it become.

## The Sims, as a model
From general knowledge, not looked up: wants drive a character that acts alone, objects advertise what they satisfy, and you nudge. That fits a stick you see for 20 seconds. Building and shopping do not.

## Hardware

- [Plus2](https://docs.m5stack.com/en/core/StickC-Plus2) †: 200 mAh, 2 MB PSRAM, 8 MB flash, mic, motion sensor, clock, buzzer, IR.
- No current figures published for the Plus2. Users of the first M5StickC report about [6 mA in light sleep](https://community.m5stack.com/topic/1162/getting-longer-battery-run-time). If ours matches, 200 mAh is about 33 h. A guess until measured.
- GPIO4 must [stay high in deep sleep](https://community.m5stack.com/topic/6394/m5stickc-plus2-deepsleep), or the power is cut.

Not found: Bitzee, Punirunes, Peridot, Nintendogs. Not verified: a step counter inside the motion chip.
