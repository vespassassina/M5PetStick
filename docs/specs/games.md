# The village, the world and the games

Sprint 16 (the village: classmates, street, café, stalls, people) built 2026-12-30; not yet tried on a stick. Sprints 17–20 are not built yet. What I assumed is marked **(A)**.

## What for
There is somewhere to go and someone to meet. When you want to play, there is a real game in your hand, one minute long.

## What he has already
School, three sums, a square cap. Friends who visit, parties. Eight cities by plane: Paris, Rome, New York, London, Tokyo, Cairo, Rio, Sydney, each with a landmark, a postcard and a souvenir. Four places by boat. This spec builds on them and changes none.

## Rules
- Two buttons, tilt and shake. If it needs more, it is not for this stick.
- A game is a minute, a level two. Stop any time, nothing lost.
- No losing. You fall, you get up. A bad round gives less, never takes.
- He lives there too: without you he goes to the village and rides on his own, and it is good to watch.
- All of it works with no Wi-Fi.
- All drawn and named by us. Old games give the feel, not their characters, maps or music.

## School friends
- Three classmates, each with a name, a coat and one thing they love. Drawn once from a number, the same for all his life.
- Class is no longer only him: they raise a hand, whisper, get one wrong.
- Break after the sums: ball, a chase or a shared snack. You help or you watch.
- A classmate grows with him. They come to visit, to parties and to the village. One may be who he marries later.

## The village
Left of the island, past the door he has **(A)**. One street, wider than the screen, the camera follows.

| Place | He | Costs |
|---|---|---|
| Café | sits with a coffee; a while of quick steps after. Cocoa for a baby | 2 shells |
| Bakery, fruit stall | picks a snack he does not have at home | 1 to 3 shells |
| Square | meets who is there: classmates, a fisher, a baker, a musician | free |
| Shop | the shop of [shop.md](shop.md), with a door | as there |
| Station, jetty | leaves for the cities and the sea | free, as today |

People keep hours: bread in the morning, music at dusk, nobody in a storm. Food at home stays free. He is never hungry for want of shells.

## Wheels
| Ride | Feels | From |
|---|---|---|
| Skateboard | tilt to lean, A to jump, a trick in the air | Pupil |
| Bicycle | A in rhythm to pedal, a bell on B | Pupil |
| Electric scooter | hold A to go, smooth, a light at night, charge it at home | Teen |

He rides to the village and to school on his own. In your hand it is a one-minute ride along the shore. Helmet on, always.

## Walk in the places
Today a city is a picture and a postcard. Then it is a place: three screens wide, he walks where you tilt, three things to find, one short game.

| Place | By | The game |
|---|---|---|
| Paris, Eiffel Tower | plane | up the stairs, lifts and birds in the way |
| Rome, Colosseum | plane | find the way through the arches |
| Pisa, the tower (new) | plane | tilt to keep it, and him, from falling over |
| Cairo, pyramids | plane | a dark maze with a lamp |
| Tokyo, New York, London, Rio, Sydney | plane | one each, later |
| Four islands | boat | caves and beaches made from a number |

All three found: a gold frame on the postcard.

## Games
| Game | Like | Buttons |
|---|---|---|
| Catch | fruit falls, tilt to be under it | tilt |
| Hop | clouds, up and up | tilt, A |
| Bricks | a paddle and a wall | tilt, A |
| Runner | the skateboard, faster and faster | A |
| Snake | a caterpillar in the garden | A left, B right |
| Beat | his guitar, press on the note | A, B |

A box of cartridges at home. He plays them himself and is not good at it. Best score kept, and he brags. Shells: 1 to 3 a round, 10 a day **(A)**.

## Caves
Small rooms seen from above, one screen each, in the way of the old adventure games. A key, a door, a block to push, a thing that jumps, a chest. Tilt to walk, A to use, B to swing a stick. Five to nine rooms. Nobody dies: a bump sends him to the last door.

## Can the world make itself?
Yes, two ways.

1. **From a number, on the stick.** Same number, same cave, so 4 bytes keep a whole one. Free, no Wi-Fi, a new one each day. A program lays rooms, then keys and doors in an order that can be done.
2. **By AI, on the server.** It picks a theme, names, colours, who is there, the shape of the rooms, as data. Off by default. See [server.md](server.md).

Both go through the same check: the stick walks the map in its head from door to chest. If it can not get there, that map is thrown away and the next number is used. So AI can be odd but never unfair.

The first is built first. The second only feeds it.

## Done when
- GA1 The same three classmates in class, at a party and in the village, also after a restart.
- GA2 He goes to the village, buys a coffee and comes home with no button pressed.
- GA3 No shells: he still eats, at home.
- GA4 Each ride can be done with one hand, and he does it alone too.
- GA5 In Pisa, the things found stay found; the postcard gets its gold frame.
- GA6 Ten thousand caves from ten thousand numbers: each can be finished. A test on the Mac.
- GA7 A game can be left at any second; the pet, his needs and the clock are right after.
- GA8 25 pictures a second in the games on the stick **(A)**. Measured, not guessed.
- GA9 An old save loads: same pet, same shells, same postcards.

## How
- `core/street.*` the village, `core/ride.*` wheels, `core/arcade.*` games, `core/cave.*` making, checking and walking. Pure logic, tested on the Mac like the rest.
- `Go` gets Village, Ride, Play. The bottom button's row is long already: Play and Ride open a second row **(A)**.
- Saved: a number for the classmates, best scores, things found, about 40 bytes. A new save version with a migration test.
- Speed first: the slowest picture measured on the stick is 101 ms, seen once in a minute. Sprint 17 starts by finding out what it is.

## Sprints
| Sprint | You can | Holds |
|---|---|---|
| 16 | Follow him to the village and meet his classmates there | Classmates, street, café, stalls, people. Prices need Sprint 10; before it, all free |
| 17 | Play three games and ride a skateboard | Speed probe, Catch, Hop, Runner, skateboard, then bicycle and scooter |
| 18 | Walk in Pisa, Paris and Rome | Walking places, Pisa, three games, gold frames |
| 19 | Go down a new cave each day | Made from a number, the check, rooms, keys, chest |

Sprint 20, places and levels by AI, is in [server.md](server.md).

## Not doing
- Copies of old games, their figures or tunes. Running old game files.
- Fights with blood, lives, ads, a score on the internet.
- Two sticks in one game. Later, maybe.

## Open
1. What first: village or games? Default: village, he gets more to do each day.
2. Coffee for a pet? Default: yes from Teen, cocoa before.
3. Is the village to the left, or a trip by road? Default: to the left, you see him walk there.
