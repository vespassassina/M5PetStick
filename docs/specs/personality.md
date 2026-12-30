# Who he is

Proposed 2026-12-30. Built without AI as Sprint 21, see [Built](#built). What I assumed is marked **(A)**.

## What for
No two are alike. After a month you know what he is like, and so does he. You can open his tree and see how he got there.

## What he has already
Three traits from the egg (bold, lively, curious), habits from your praise, two grown forms, skill in six hobbies, how close each friend is. They stay, with their values. The tree grows out of them.

## Rules
- Born with a little, made by living. The egg gives the trunk, days give the branches.
- You see it in what he does, first. The tree only explains it.
- No bad ones. A shy pet, a lazy pet and a fussy pet are all good pets. No score, no best tree.
- A dislike is funny, never a need gone wrong. He pulls a face and eats something else.
- It all works with no server and no AI.
- It turns slowly. One odd day changes nothing. A branch takes days to grow, and a thing long left fades but does not fall off.

## The tree
Five limbs. Each starts as a bud.

| Limb | Holds | Grows from |
|---|---|---|
| Temper | bold or careful, lively or calm, curious or homely, chatty or quiet, tidy or messy | what he does, how you are with him |
| Skills | cooking, fishing, sums, guitar, flying, skating, talking | doing it |
| Hobbies | the six, then their kinds: guitar, then sad songs | doing it by himself |
| Tastes | food, places, weather, people, liked and disliked | trying it: he can not like what he never had |
| Mind | what he thinks and asks about: stars, sea, robots, love, bread | what he saw, and what he liked about it |

A twig is one thing with three facts: how strong (0 to 100, or below 0 for a dislike), the day it came, and what it came from. "Fears storms. Day 9. Two storms outside."

| Depth | Comes | Example |
|---|---|---|
| 1 limb | egg | Tastes |
| 2 branch | from baby on | Food |
| 3 twig | from pupil on, after 3 times | likes fish |
| 4 leaf | from grown on, after 10 times | grilled, on a beach |
| deeper | with AI, on the server | likes lighthouses, the ones with red stripes |

At birth: five temper values, two likes, one dislike, one thing he wonders about. All from his number, so the egg is a promise.

## What it changes
- What he picks to do, where he asks to go, what he orders, what he buys.
- What he says, which emote, how fast he comes when you call.
- Friends: two with a shared like get close sooner. An opposite makes a good story.
- Trips: a careful one takes the boat, a bold one skis the steep side. See [trips.md](trips.md).
- Posts: he writes about what is in his tree. See [server.md](server.md).
- Children: each limb from one parent or the other, with one surprise.

## Seeing it
On the server, a page: a drawn tree, seed at the bottom. Thick is strong. A like has a flower, a dislike a thorn. Touch a twig: what, since when, why, and the picture of that day if there is one. A slider plays his life from seed to today: the server keeps his tree of each night for good. Pets in space keep theirs, and two can stand side by side.

On the stick: a small tree in the garden with as many branches as he has **(A)**. No list, no numbers.

## With AI
- The director is told the ten strongest twigs, so he answers like himself.
- Once a day it may offer one deeper leaf, hung on a twig the stick grew, with the day it comes from. No twig, no leaf.
- Deep leaves change words and posts, not his body. The stick never needs them.
- You can prune any leaf AI grew. Not what he lived.

## Done when
- PE1 A thousand eggs: no two hundred alike in likes, dislikes and temper together; no value stuck at an end.
- PE2 Two pets from the same egg, one fished with and one danced with for 30 days, choose differently in more than half of their free time. A test on the Mac.
- PE3 A food he dislikes gets a face and he still ends the day fed.
- PE4 Each twig on the page says why it is there, and it is true against his news.
- PE5 The pet on the stick today keeps his traits, hobbies and friends after the update.
- PE6 AI off: the tree grows to depth 4.

## How
- `core/twigs.def`: one table of 149 things, each with its parent and what feeds it, read by the stick and the Hub. `core/tree.cpp` grows it. Pure logic, tested on the Mac.
- Saved: up to 64 twigs at 4 bytes, about 280 bytes with the day's counts, in save version 9. When full, the weakest makes room; the server remembers it.
- `liking()` in `core/game.cpp` is where he chooses today. It asks the tree from then on. The old habits are read into it once.

## Not doing
- Personality tests, types with letters, a mood that punishes you.
- Politics, religion, illness and sex as topics. He is a pet.

## Open
1. Can you name things he should love? Default: no, but what you do with him steers it.
2. Is the tree in his garden on the stick? Default: yes.

## Built
Sprint 21, 2026-12-30. Tested on the Mac and against a local Hub. Not yet on a stick.

- The tree on the stick: born from his number, grown by what he does, slow to turn, fades, 64 twigs, depth 4. Older pets get their traits, habits, hobbies and friends read into it once.
- It changes what he picks to do in his free time and at home.
- A small tree in the garden.
- The Hub: one tree a night, kept for good; `/p/<name>/tree` with flowers, thorns, why, since when, the picture of that day, a slider, past pets' trees. The slider shows the last night at or before the day you pick.

Not built:

- AI: deeper leaves, the director, pruning.
- What he says, which emote, how fast he comes, where he asks to go, what he orders or buys.
- Friends closer by shared likes, trips chosen by temper, posts from the tree, children taking limbs from each parent.
- Chatty and tidy turn, but change nothing yet.
- A why is the thing that feeds the twig. It is not matched against the news entry by entry.
