# Long trips

Built 2026-12-30 (first three places: the Alps, Sardinia, Rome and Pisa; not yet tried on a stick). Later places, AI-made places and tilt rides wait on Sprints 15, 17 and 20. What I assumed is marked **(A)**.

## What for
He goes away for days, and you follow him there. He skis, swims, eats too much, stands in front of old stones, and sends pictures. It is his holiday and your small window on it.

Today a city takes half an hour to two hours: one landmark, one photo, one souvenir. Those stay, as day trips. This is the other kind.

## Rules
- From one to seven days, in real time **(A)**. You see how long before he goes.
- He is never gone. Take the stick and you see him where he is, at what he is doing now.
- He looks after himself there. No hunger, no alarm, no guilt.
- You can call him home at any time. He comes that evening, happy, with what he has.
- He never leaves on his birthday, before a wedding or with an egg in the basket.
- He may ask, you say yes. Alone he goes only if you turned that on **(A)**.
- At least a week at home between two **(A)**.
- No Wi-Fi, no server: same trip, same pictures on the stick.

## Where
A place is a kind of land, a landmark or two, and a menu. The first six, one of each kind:

| Place | Kind | He does | Eats | Sees |
|---|---|---|---|---|
| The Alps | snow | ski, sledge, snowman, sauna | fondue, cocoa | Matterhorn |
| Sardinia | beach | swim, snorkel, sandcastle, nap | grilled fish, ice cream | sea caves |
| Rome and Pisa | old city | walk, sketch, throw a coin | pizza, gelato | Colosseum, leaning tower |
| Paris | city | café, museum, boat on the river | croissant | Eiffel Tower |
| Japan | city and hills | train, hot spring, arcade | ramen, sushi | Mount Fuji, temples |
| Kenya | wild | jeep, night fire, stars | stew, mango | elephants, giraffes |

Later: Egypt, New York, Rio, Norway for the northern lights, Iceland. With the maker, any place you ask for.

By plane, boat or train. The way there is part of it: an hour or two, a window seat **(A)**.

## A day there
| When | He |
|---|---|
| Morning | breakfast, then the big thing of the day |
| Noon | a restaurant, picked by his taste |
| Afternoon | the second thing, or a nap if he is a calm one |
| Evening | walk, dinner, music, people |
| Night | hotel, tent or hut. Asleep, no beeps |

- What he does comes from his tree: [personality.md](personality.md). A curious one sees two museums. One who hates cold stays by the fire and says so.
- Hours are his place's own. If it is night there, he sleeps, though it is noon here.
- Weather there: the real one if the stick has Wi-Fi, else what the season gives.
- Something small goes wrong or right each day: a lost hat, a new friend, rain on the beach, a dog.
- Each trip has a thread, so it reads as a story: he looks for something, and on the last day he finds it, or not.
- Family: from the wedding on they come along, if you like.

## You, meanwhile
- Hold him and he waves. A: he takes a picture with you in mind. B: he shows what he is at.
- Twice a day he asks: this or that? Two pictures, two buttons. No answer, he picks.
- Tilt still works on skis, a board and a boat: a minute's ride. Needs Sprint 17.
- Claude's messages still come.
- Asked nothing for a day, he does fine.

## Pictures
- Three to five a day, each with place, thing and hour, and one line in his words.
- They go to his page when there is Wi-Fi. No Wi-Fi: they wait.
- The stick holds 48. A week could push yours out. So his trip pictures get their own 12, best ones kept, and never take the place of one you took.
- Until they are sent, a picture is kept as what it showed, about 24 bytes, and drawn again for the page.

## Home again
The door, a bag, a tan or a red nose for a day. A souvenir on the shelf, an album on his page, a new dish he can cook, one or two new twigs on his tree. He tells friends who visit about it, for too long.

## Done when
- TR1 A seven-day trip run in a minute on the Mac: each day different, no thing twice in a row, meals at mealtimes, asleep at night there.
- TR2 The stick is off for two days on a trip: he is where he should be, with the pictures of those days.
- TR3 He comes home with the needs he left with, or better.
- TR4 Called home on day 2: home that evening, two days in the album.
- TR5 A bold and a calm pet in the same place for three days do clearly different things.
- TR6 The clock changed, or never set: no trip without end. Seven days on at most.
- TR7 No picture of yours is gone after three trips.
- TR8 Every place looked at by eye, day and night.

## How
- `core/journey.h/.cpp`. The plan of a trip comes from one number, the place, the date and his tree, so the stick can work out any hour of it without having been on.
- Saved: place, start, number, choices you made, about 40 bytes.
- Places are tables and drawings in the shape the maker uses, so AI-made ones are the same thing.

## Not doing
- Tickets, money for hotels, visas. He pays with charm.
- Real maps, real restaurants by name.

## Open
1. Longest trip? Default: seven days.
2. May he leave without asking? Default: no.
3. Which three places first? Default: the Alps, Sardinia, Rome and Pisa.
