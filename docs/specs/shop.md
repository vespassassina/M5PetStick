# The shop

Sprints 10, 11, and 12 built 2026-12-30 (shells, stall, wardrobe, 24 items across wearables/home/garden/toys, gift boxes, birthdays, friend gifts, save version 11; not yet tried on a stick). What I assumed is marked **(A)**.

## What for
You have a reason to come back, and he looks like yours. Shells come in from what you two already do. You spend them on things he wears, uses and shows you.

This replaces one line of [life.md](life.md): "Not doing: money". Shells are not wages and he has no job. They are what the island gives back.

## Rules
- Only shells, found by living. Never real money, never a code to buy.
- No guilt. Nothing is taken away, nothing runs out, nothing wears off. A day without shells costs nothing.
- Never needed. Food, cuddles, school, trips and love stay free.
- No chance. You see what you buy and what it costs. No boxes, no sale that ends tonight.
- All that you have stays when he leaves for space. The next one finds the wardrobe full.

## Shells
The coin is a shell **(A)**. A small one flies from him to the corner, with the count, for two seconds. No count on the island otherwise.

| For | Shells | At most a day |
|---|---:|---:|
| A cuddle or a meal he wanted | 1 | 10 |
| Ball brought back | 1 | 5 |
| A hobby seen to its end | 2 | 6 |
| A right answer at school | 2 | 6 |
| A fish landed; a new kind 10 | 3 | 15, new kinds on top |
| 1000 steps | 2 | 20 |
| Home from sea or a city | 5 | 15 |
| Claude done with a piece of work | 2 | 20 |
| You answered Claude when it waited | 1 | 5 |
| First hello of the day | 5 | 5 |

Once only: a new age 20, graduation 30, the wedding 50, all 12 finds 50, all 8 cities 50.

A normal day is about 30 shells, a very busy one about 100 **(A)**. A hat is a day or two. The big things are two weeks.

Why a cap: without one, the best way to play is to press one button all evening. Only a want that was real pays, so feeding a full pet gives nothing.

### Claude
It works with the link that is there (Sprint 6). The stick already learns three things: working, waiting, done. "Done" pays when it was working for at least 30 s before **(A)**, so ten tiny questions are not ten prizes. Nothing about what you asked leaves the computer. It pays with the screen off too; he shows it when you come back.

Tokens are not counted. Paying for them would reward spending money.

## The shop
A small stall on the beach near the jetty, with a striped roof. The bottom button gets one more picture: a shell. He walks there and the shelf fills the screen.

- B next thing, A take it, C out. Same as everywhere.
- One thing at a time, large, on him. You see him wear the hat before you pay.
- Under it a shell and the price. Enough: green. Not enough: grey, and A makes him shrug. Locked: a dark shape and the picture of what opens it.
- A buys. He puts it on at once and is happy. There is no "are you sure": it cannot be a mistake that costs, because A on the last thing you bought within 10 s gives it back **(A)**.
- Six things on the shelf. They change at midnight and all come round again. What you own is not among them. With no clock set they change with his own days.

### The wardrobe
In the house, next to the bed. The bottom button shows a hanger when he is inside. B next, A on or off, C out. One thing on the head, one on the face, one at the neck, one in the hand.

Clothes that mean something win: school cap at graduation, chef's hat at the stove, nightcap in bed. Then his own comes back.

## What there is
34 things to start, colours counted, in the order they open.

| Kind | Things | Shells | Opens |
|---|---|---:|---|
| Head | Beanie, cap, straw hat, flower, bow, party hat | 20–40 | From the start |
| Head | Top hat, pirate hat, viking helmet, crown | 80–200 | All 4 kinds of fish, 3 trips at sea, the 3 finds from the ice, elder |
| Face | Round glasses, sunglasses, star glasses, moustache | 30–60 | Pupil |
| Neck | Scarf in 3 colours, bow tie, medal | 25–60 | Toddler; medal: graduation |
| Hand | Balloon, pinwheel, small flag of a city he saw | 20–40 | Toddler; flag: that city |
| Home | Globe, cactus, star lights, aquarium, record player | 60–150 | House level 1, 2, 2; 3 kinds of fish; level 3 |
| Garden | Swing, lanterns, bird house | 100–250 | Teen |
| Toys | Kite in 2 colours, better ball, bubbles | 40–80 | Toddler |

Home, garden and toys do something. The aquarium holds the fish he caught. The record player makes him dance. The swing is a new thing he does by himself. Friends use them too.

## Gifts
A gift is a thing from the shop that you wrap **(A)**: hold A instead of a short press. It lies in front of him in a box. He walks round it, shakes it, looks at you, opens it. Then he likes it, loves it, or is puzzled and wears it anyway. He is never unhappy with it.

- What he loves follows what he is already: bold, lively, curious.
- He gives too. A close friend brings a thing from the shelf, once a week at most. On his birthday, every 30 days, one is free.
- The sweetheart likes gifts. One counts like half a date, once.

## Done when
- SH1 Each line of the shell table pays what it says and stops at its cap. A test presses A 1000 times on a full pet and gets nothing.
- SH2 The caps start again at midnight. Setting the clock back or forth does not pay twice.
- SH3 The count never goes below 0 or over 9999, and a purchase takes the price exactly once, also when the power goes in the middle.
- SH4 Every thing is drawn on all 8 species, 6 ages, 4 poses, day and night, and looked at. None covers the eyes, glasses excepted.
- SH5 A locked thing opens by its rule and stays open.
- SH6 What he wears survives a restart, a trip and the ship to space.
- SH7 Saves of version 1 to 6 load. A pet that is here today keeps everything, and gets shells once for what he has done already, 200 at most **(A)**.
- SH8 The slowest picture stays under 50 ms.
- SH9 All of it works without a network and without Claude.

## How
- `core/shop.h`, `core/shop.cpp`: a table of things (kind, price, rule, picture) and pure rules. Nothing about the device.
- Save version 7: shells (2 bytes), 10 counters for today and their date (12), owned (8, a bit each, room for 64), worn (4), last bought (1). About 30 bytes more. Pictures live in the program, not in the save.
- Hats exist already for work, school and sleep and are placed by species and age. Things use the same places. That is the real work: 8 bodies, 6 sizes.
- Prices sit in one table. After a week with real numbers they change there.

## Sprints
| Sprint | You can | Holds |
|---|---|---|
| 10 | Earn, buy a hat, see him wear it | Shells, stall, wardrobe, 12 things, save 7 |
| 11 | Fill his home and garden | Home, garden, toys, locks |
| 12 | Give and be given | Boxes, what he loves, birthday, friends' gifts |

Sprint 10 alone is worth having. Stop there if it is not fun.

## Not doing
Real money. Trading between sticks. Loot boxes. Streaks that break. Things that make him stronger or less hungry. Your own drawings: later, from the setup page.

## Open
Each has a default, used if you say nothing.

1. Shell, or something else? Default: shell.
2. Does Claude pay? Default: yes, at most 25 a day, so he is still yours and not your office's.
3. Do things stay for the next pet? Default: yes.
4. Shells for what he did before the shop? Default: yes, up to 200.
