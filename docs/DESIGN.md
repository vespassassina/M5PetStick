# Design

![Mock-ups, true pixels](mock/screens.png)

Left to right, top to bottom: found something, tools, rain, ages, night, blow, lived-in island, Claude waits.
Frames come from `docs/mock/mock.cpp`, drawn with the game's own renderer. Nothing in them works yet.

![Second sheet](mock/life.png)

House, choice at sea, postcard, StackChan visits.

## Idea
A Tamagotchi that has a life. It lives on its island like a Sim: it cooks, sleeps, reads, sails off and comes back with a story. You are its friend, not its nurse.

## Pillars
1. **Alive.** Reacts at once. Has wants, not meters.
2. **Has adventures.** It sails out, asks you left or right, sends a postcard. Your steps speed the boat.
3. **Grows.** Body, character, skills, house, island. All shaped by how you two live.
4. **Has friends.** StackChan, Claude, later another stick.
5. **No guilt.** It never dies. Leave it, it sulks and the grass grows. Come back, it runs to you.

A feature that serves none of the five does not get in.

## Loop, 20 seconds
Pick up. It greets you and shows what it found. Do one thing. Put down.

## A life of its own
It picks what to do from its wants, its character and what is near.

| Want | Fed by |
|---|---|
| Hunger | Apple, stove |
| Energy | Bed |
| Fun | Ball, a book on the sofa, fishing, adventures |
| Company | You, friends; alone, the fire |

It would manage without you. With you it is happier, braver, and learns faster.

## Home
One room, two screens wide: door, window, seat, fire, shelf, stove, bed. The window shows the real sky.

| Days | Walls | Seat | Bed | New |
|---|---|---|---|---|
| 0 | Planks | Cushion | Straw | Small fire, stove, shelf |
| 1 | Cream | Armchair | Wooden | Brick fireplace, rug, curtains |
| 3 | Green | Sofa | Wooden | Plant, lamp, cupboard |
| 7 | Rose | Velvet sofa | Four-poster | Bookshelf, painting, fairy lights |

The house outside grows with it.

## Friends
| Who | Link | What you see |
|---|---|---|
| AgentChan | Wi-Fi | An envelope over his head, at sea too. It hears about the pet's big moments |
| StackChan | through AgentChan | The robot slides in, they face each other for a minute, hearts; the real one reacts |
| Claude | Bluetooth | Idle: a spark floats by. Working: he sits at a laptop. Waiting: a sign with "!". Done: a hop and a tick |

Friends of his own kind of life: up to four, met at school and on visits. Closer each time; a close one brings a present. Those in space come by ship. They need no network.

Love, from grown: a friend he likes a lot comes back with hearts. Three dates on three days, then a wedding under an arch of flowers. The one he loves lives with him from then on, at home, on the island, in town and in the ship. Two days later there is an egg in a basket, a day after that a child: the shape of one parent, the coat of the other. Three at most.

## The world
From teen he flies to eight cities, each with one landmark you know at once. Half the trip is flight, the middle is town. He brings a postcard, and a souvenir for the shelf.

The pet is whole with no network. Friends add, never gate.

## Controls
| Do | Get |
|---|---|
| B | Next tool: apple, hand, ball. In its row: the next thing, after the last the arrow |
| A | Opens the tool's row, then does the thing. On the arrow, goes back |
| C | Next thing to do together, only what he can do now, five in view. A does it |
| A when there is an envelope | Opens the mail. Any button turns the page, the last one closes it |
| A when the bobber dips | Three pulls land the fish. B or C stops |
| Tilt in the plane | Up and down, for stars. B lands. He cannot crash |
| B or C at sea, asked | The place at the top, or at the bottom |
| A in town, by day | A photo, for the postcard |
| C 1 s | Screen off |
| A 3 s | Setup, by phone |
| B about 1 s | A picture |
| B 3 s | Set the clock |
| A+B 3 s | Calls the ship. A again and he leaves for space, B and he stays |
| Pick up | It looks at you |
| Shake | Dizzy |
| Face down | Tucked in |
| Rock gently | Lullaby |
| Blow | Seeds fly, it chases |
| Clap | It comes |

C is the bottom button with USB on the right. First press shows the row, 3 s later it leaves.

## Setup
Two QR codes: join the stick, then open the page. The page follows the root `DESIGN.md` (theme `warm`). This file is the game's look, that one is the page's.

## Look
- 240x135, whole pixels, no smoothing. Colours come from `core/render.cpp`; add there, nowhere else.
- No text on the island. Mail is the one place with words. No bars. A want is a bubble with one icon in it.
- One bubble at a time. Strongest want wins.
- Icons 11 to 13 px, readable at arm's length.
- Tool row: navy plate, yellow frame on the chosen one.
- A tool's row slides in from the right over the tools, an arrow first. Back slides it off, 0.25 s.
- Nothing he says is drawn under a menu: bubbles move down.
- The pet is the brightest thing on screen, day or night.
- Sound: sweeps, never single beeps. Rising asks or is glad, falling is sad or tired. Pip in the middle, Ember low, Bubble high. Silent asleep.
- Indoors at night: dim blue, warm near the fire. The fire is the only thing that moves when it sleeps.

Icon meanings are not explained on the stick. Test: hand it to someone, they feed it within 30 s.

## Web Hub and Blog (Phone-First, Pet-Themed)
The Hub and pet pages (`server/src/app.css`) share the visual DNA of the M5StickC Plus2 renderer (`core/render.cpp`): pixel-crisp art, tactile game plates, and polaroid memories, usable effortlessly on a phone (360px+) and desktop.

- **Palette tokens** (layered over `design/tokens.css`, no raw colours in components):
  - **Light (Day Island)**: sunny paper `--bg: #f6f3ea`, crisp card `--surface: #fffdf8`, sky accent `--sky: #7ec8f2`, meadow green `--meadow: #4fae4a`, stick navy plate `--plate: #222b4f`, gold highlight `--gold: #ffd447`, warm ink `--text: #1c2238`.
  - **Dark (Starry Night)**: night sky `--bg: #11162b`, cozy room card `--surface: #1a213d`, lamplight gold `--gold: #ffd447`, twilight blue `--sky: #4a8fd6`, soft meadow `--meadow: #5ec250`, starlight ink `--text: #f3f5fc`.
  - Automatic `prefers-color-scheme` with a one-tap sun/moon toggle in the top bar.
- **Visual motifs**:
  - 16:9 pet photos keep `image-rendering: pixelated` inside crisp navy screen bezels (Hub cards) or white polaroid frames (Diary & Pictures).
  - Active tabs and highlights echo the stick's navy plate + sunny gold frame.
  - Status dot uses live meadow green (`here`) with subtle pulse, amber (`away`), or muted stone (`not heard`).
- **Mobile-first layout**:
  - Sticky translucent top bar (`48px`), single-row, never wraps.
  - Pet hero card with pixel-framed avatar, stage badge, live activity, and segmented pill navigation (`Diary`, `Pictures`, `Tree`), all `>= 44px` touch targets.
  - Menu Guide sits in a sticky sidebar on desktop (`> 900px`) and collapses cleanly inside a `<details>` toggle on phone so content comes first.
  - Slideshow has swipe + visible prev/next/fullscreen/close buttons with `env(safe-area-inset-*)`.
  - Form inputs stay `>= 16px` on mobile to prevent iOS Safari zoom; drag-to-reorder on the Hub only enables on fine-pointer devices so touch scrolling never fights it.
