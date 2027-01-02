#include <cstdio>
#include <cstring>
#include "game.h"
#include "feast.h"
#include "pack.h"
#include "emote.h"
#include "brain.h"
#include "inner.h"
#include "hub.h"
#include <algorithm>
#include <cmath>
#include <iterator>
using namespace inner;

static constexpr float LEFT = 60, RIGHT = WORLD - 60, GROUND = 108;
static constexpr float TREES[2] = {130, 455};
static constexpr float HOUR = 3600, AWAY_MAX = 48 * HOUR;
static constexpr float WANTS = 60;  // above this it shows and acts
static constexpr float UNLOVED = 30;  // of his love for you: below this he is sad
static constexpr float SNUG = 55;  // at sea no want goes above this
static constexpr float SELF = 85, CARED = 45, CARE_TIME = 8;  // above SELF he helps himself, down to CARED

float inner::rnd(Game &g) {  // 0..1
  g.rng = g.rng * 1103515245u + 12345u;
  return (g.rng >> 16 & 0x7fff) / 32767.f;
}
void inner::add(float &want, float v) { want = std::clamp(want + v, 0.f, 100.f); }

static float lo(bool in) { return in ? DOOR : LEFT; }
static float hi(bool in) { return in ? ROOM - 30 : RIGHT; }
void inner::say(Game &g, Sound s) {
  static constexpr Sound JOY[] = {Sound::Happy, Sound::Happy2, Sound::Happy3, Sound::Happy4};
  static constexpr Sound DANCING[] = {Sound::Dance, Sound::Dance2, Sound::Dance3};
  static constexpr Sound PURRING[] = {Sound::Purr, Sound::Purr2};
  const uint32_t his = gene(g, Gene::Voice) % 12;  // where in the tunes he likes to start
  if (s == Sound::Happy) s = JOY[(g.turn++ + his) % std::size(JOY)];
  else if (s == Sound::Dance) s = DANCING[(g.turn++ + his) % std::size(DANCING)];
  else if (s == Sound::Purr) s = PURRING[(g.turn++ + his) % std::size(PURRING)];
  g.sound = s;
  g.talk = voice_length(s);
}

void stir_rng(Game &g, uint32_t entropy) {
  uint32_t x = g.rng ^ g.id ^ entropy ^ 0x9E3779B9u;
  x ^= x >> 16;
  x *= 0x85EBCA6Bu;
  x ^= x >> 13;
  x *= 0xC2B2AE35u;
  x ^= x >> 16;
  g.rng = x ? x : 1u;
}
int home_level(const Game &g) {
  const int st = stage(g);
  return std::max<int>(g.l.house, (st >= Toddler) + (st >= Pupil) + (st >= Teen));
}
int age(const Game &g) { return (stage(g) > Baby) + (stage(g) >= Grown); }

const char *const CRITTER_NAME[CRITTERS] = {
    "Firefly", "Pixel Fox", "Golden Crab", "Stag Beetle", "Moss Frog", "Cloud Moth",
    "Sand Gecko", "Starfish", "Red Panda", "Paper Crane", "Crystal Snail", "Moon Owl"};

bool fishing(const Game &g) { return g.casts > 0 && !g.inside && g.x == POND; }
int skill(uint16_t uses) { return (uses >= 5) + (uses >= 15); }
int island_level(const Game &g) {
  int n = 0;
  for (int i = 0; i < FINDS; i++) n += g.finds >> i & 1;
  return (n >= 2) + (n >= 5) + (n >= 8) + (n >= 12);
}
static uint32_t new_id(Game g) {  // a copy: his number does not move the island's dice
  const uint32_t high = uint32_t(rnd(g) * 32767) << 16;
  return high | uint32_t(rnd(g) * 32767) | 1;
}
void seed_traits(Game &g) { for (auto &v : g.trait) v = int8_t(int(rnd(g) * 200.99f) - 100); }
float liking(const Game &g, Act a) {
  const float bold = g.trait[0], lively = g.trait[1], curious = g.trait[2];
  const float by[] = {-lively, -bold, curious, -curious, (bold + lively) / 2, lively};
  static constexpr uint8_t TWIG[] = {tree::id::sofa, tree::id::fire, tree::id::shelf, tree::id::stove, tree::id::outdoors, tree::id::dancing};
  const int fond = tree::strength(g, TWIG[int(a)]), most = g.habit[int(a)] ? std::max(int(g.habit[int(a)]), fond) : fond;  // praise or the tree, the stronger
  return (1 + by[int(a)] / 200) * (1 + most / (most < 0 ? 200.f : 100.f));
}
int season(int month, bool south) { return (month % 12 / 3 + (south ? 2 : 0)) % 4; }
float wind(const Input &in) {
  switch (in.sky) {
    case Sky::Storm: return 1;
    case Sky::Rain: return .6f;
    case Sky::Snow: return .3f;
    case Sky::Fog: return .05f;
    default: return .1f + uint32_t(in.now.d * 7919 + in.now.mo * 104729 + in.now.y) % 97 / 97.f * .5f;
  }
}
void inner::note(Game &g, Moment m) { g.moments |= 1 << int(m); }
static void act_seen(Game &g, Act a) {
  if (a != g.last) g.praised = false;
  g.last = a;
  g.last_hobby = -1;
  if (!g.praised) g.taught = 5;
}
static void pack_up(Game &g) { g.solo = false; g.casts = g.pulls = 0; g.line = g.bite = g.pull_t = g.lost = 0; }  // no more fishing
static void cast(Game &g) {
  static constexpr float QUICK[] = {1, .8f, .6f};
  g.pulls = 0;
  g.bite = g.pull_t = 0;
  g.line = (4 + rnd(g) * 8) * QUICK[skill(g.caught)];
}
static float cared(const Game &g, const float *want) { return want == &g.hunger ? CARED - 5 * skill(g.cooked) : CARED; }  // a good cook eats well

bool pet_night(int hour) { return hour >= 21 || hour < 7; }
static void body(Game &g, float weight, float fit) {
  g.weight = std::max(-100.f, std::min(100.f, g.weight + weight));
  g.fit = std::max(0.f, std::min(100.f, g.fit + fit));
}
Build build(const Game &g) {
  return g.weight >= 30 ? Build::Chubby : g.fit >= 40 ? Build::Athletic : g.weight <= -30 ? Build::Slim : Build::Plain;
}

int apple_count(const Game &g) {
  int n = 0;
  for (auto &a : g.apples) n += a.on;
  return n;
}

Want want(const Game &g) {
  const float v[] = {WANTS, g.hunger, g.energy, g.fun, g.love};
  return Want(std::max_element(v, v + 5) - v);
}

Feeling feeling(const Game &g) {
  if (g.moods && g.temper >= WANTS) return Feeling::Angry;
  if (g.hunger > WANTS) return Feeling::Hungry;
  if (g.energy > WANTS) return Feeling::Tired;
  if (g.moods && g.bond < UNLOVED) return Feeling::Sad;
  if (g.moods && g.lonely > WANTS) return Feeling::Lonely;
  return g.fun > WANTS ? Feeling::Bored : Feeling::Fine;
}
void company(Game &g, float less, float love) {
  add(g.lonely, -less);
  add(g.bond, love);
}
static void cross(Game &g, float much, float hurt) {
  if (!g.moods) return;
  add(g.temper, much);
  add(g.bond, -hurt);
}

bool yawning(const Game &g, const Input &in) {
  return in.battery < 15 && !g.asleep && std::fmod(g.t, 7.f) < 1.2f;
}

static void count(uint16_t &n) { n += n < 65535; }

Apple *inner::drop(Game &g, float x, float height) {
  Apple *spot = nullptr;
  for (auto &a : g.apples)
    if (!a.on || (!spot && a.in != g.inside)) { spot = &a; if (!a.on) break; }  // none free: the one he cannot reach
  if (!spot) return nullptr;
  *spot = {std::clamp(x, lo(g.inside), hi(g.inside)), height, true, g.inside};
  g.touched = true;
  return spot;
}

static bool tasty(const Game &g, const Apple &a) { return a.on && a.in == g.inside && g.stuffed == 0 && (a.thrown || g.hunger >= 20); }
static bool after(const Game &g) {  // you threw something: nothing else matters
  bool any = g.ball.on;
  for (auto &a : g.apples) any |= a.thrown && tasty(g, a);
  return any;
}
static void look_up(Game &g, float room) {  // he lets go of what he is at, and you throw to where there is room
  if (g.x < lo(g.inside) + room) g.dir = 1;
  if (g.x > hi(g.inside) - room) g.dir = -1;
  g.aside = Aside::None;
  g.dance = g.greet = g.hug = g.cheer = g.doing = g.hobby_t = g.refuse = g.toy_t = g.pet_t = 0;
  if (!g.feast) g.party = 0;
}
void strike_up(Game &g, const Song *own) {  // asked for a tune: he drops what he is at
  if (g.hobby_t > 0 && g.hobby == Hobby::Guitar) return;
  look_up(g, 0);
  g.errand = Go::None;
  pack_up(g);
  play(g, Hobby::Guitar, own);
}
static void eat(Game &g, const Input &in, Apple &a) {
  const bool wanted = g.hunger >= 20;
  const int like = taste(g, Tool::Apple, a.kind);
  tree::feed(g, tree::Feed(int(tree::Feed::Apple) + a.kind));
  a = {};
  g.eat = 1.5f;
  react(g, like > 0 ? Event::Loved : like < 0 ? Event::Yuck : g.hunger < 20 ? Event::Snack : Event::Fed);
  if (like > 0) { g.heart = 1.5f; add(g.fun, -12); add(g.love, -12); }
  if (g.hunger < 20) g.full += 50;
  body(g, g.hunger < 40 ? 8 : 2, 0);  // a snack he did not need goes to his middle
  add(g.hunger, -30);
  company(g, 10, like > 0 ? 3 : like < 0 ? -3 : 1);
  if (like < 0) cross(g, 25, 0);
  count(g.fed);
  if (wanted) shop::earn(g, in, shop::Care);
  g.touched = true;
  if (g.full <= 80) return say(g, Sound::Eat);
  g.full = 0;
  g.stuffed = STUFFED;
  pack_up(g);
  for (auto &o : g.apples) o.thrown = false;
  say(g, Sound::Burp);
  react(g, Event::Stuffed);
}


static void live(Game &g, float s, bool night) {  // wants grow, sleep mends
  const float hours = s / HOUR, back = g.weight > 0 ? -std::min(hours, g.weight) : std::min(hours, -g.weight);  // one an hour
  body(g, back - (g.hunger >= 70 ? 4 * hours : 0), -1.5f * hours);
  const bool sleeps = night || g.nap;
  add(g.hunger, s * 100 / ((sleeps ? 16 : 8) * HOUR) * (has_quirk(g, Quirk::Foodie) ? 1.3f : 1));
  add(g.energy, night ? -s * 100 / (8 * HOUR) : g.nap ? -s * 100 / HOUR : s * 100 / (16 * HOUR) * (has_quirk(g, Quirk::Sleepyhead) ? 1.35f : 1));
  if (!sleeps) {
    add(g.fun, s * 100 / (6 * HOUR));
    add(g.love, s * 100 / (5 * HOUR));
  }
  add(g.temper, -s * 100 / (HOUR / 2));
  if (!g.moods) g.lonely = g.temper = 0;  // turned off: nothing builds up and he holds no grudge
  else {
    if (!night) add(g.lonely, s * 100 / (48 * HOUR));  // nobody but you can mend this
    if (g.lonely > WANTS || g.hunger > SELF - 5) add(g.bond, -hours);
  }
  if (g.nap && g.energy < 20) g.nap = false;
}

void inner::put(Game &g, bool inside, float x) {  // he is there now, no walking
  g.inside = inside;
  g.x = g.goal = x;
  g.door = g.doing = g.wait = 0;
  g.cross = false;
  if (g.errand == Go::Door) g.errand = Go::None;
  g.ball = {};
  gather(g);
}

bool asking(const Game &g) { return g.trip > 0 && g.place == NOWHERE && !g.early && g.span - g.trip > 4; }

bool call_home(Game &g) {
  if (journey::active(g)) return journey::call_home(g);
  if (g.trip <= 0 || g.early) return false;
  g.early = g.touched = true;
  g.trip = std::min(g.trip, 15.f);
  return true;
}

static void sail(Game &g, bool air) {
  int order[] = {0, 1, 2, 3, 4, 5, 6, 7}, n = 0;
  static_assert(CITIES == 8 && NOWHERE == 4);
  auto done = [&](int p) { return air ? g.l.cities >> p & 1 : (g.finds >> p * 3 & 7) == 7; };
  const bool first = air ? !g.l.cities : !g.finds;
  for (int i = (air ? CITIES : NOWHERE) - 1; i > 0; i--) std::swap(order[i], order[int(rnd(g) * (i + .99f))]);
  for (int full : {0, 1})  // first the places with something new
    for (int i = 0; i < (air ? CITIES : NOWHERE); i++)
      if (done(order[i]) == full && n < 2) g.way[n++] = uint8_t(order[i] + (air ? CITY : 0));
  static constexpr float FAST[] = {1, .9f, .75f};
  g.trip = g.span = !first ? (30 + rnd(g) * 90) * 60 * FAST[skill(g.trips)] : 600;  // the first one is short
  g.place = NOWHERE;
  g.errand = Go::None;
  pack_up(g);
  g.early = false;
  g.l.photo = 0;
  g.doing = g.tools = g.taught = 0;
  goodbye(g);
  g.fade = DOOR_TIME / 2;
  g.touched = true;
  note(g, Moment::Sailed);
}

static void land(Game &g) {
  g.trip = 0;
  g.asleep = g.nap = false;
  put(g, false, flies(g) ? PLANE : JETTY);
  g.dir = -1;
  g.fade = DOOR_TIME / 2;
  g.tools = 0;
  g.touched = true;
  note(g, Moment::Returned);
  if (!g.early) {
    note(g, Moment::Found);
    tree::feed(g, flies(g) ? tree::Feed::City : tree::Feed::Boat);
    count(g.trips);
    g.fun = std::min(g.fun, 10.f);
    Input dummy{}; dummy.dated = false;
    shop::earn(g, dummy, shop::Trip);
  }
  if (!g.early && flies(g)) {  // one thing from each city, and a card every time
    g.l.cities |= 1 << (g.place - CITY);
    if (g.l.cities == ((1 << CITIES) - 1)) shop::earn_once(g, shop::AllCities, 50);
    g.card = uint8_t(FINDS + g.place - CITY + 1);
  } else if (!g.early) {
    int from[FINDS], n = 0;
    for (int here : {1, 0}) {  // new from there, else new from anywhere, else one he has
      for (int i = 0; i < FINDS && !(n && !here); i++)
        if (!(g.finds >> i & 1) && (i / 3 == g.place) == here) from[n++] = i;
    }
    const int find = n ? from[int(rnd(g) * (n - .01f))] : g.place * 3 + int(rnd(g) * 2.99f);
    g.finds |= 1 << find;
    if (g.finds == ((1 << FINDS) - 1)) shop::earn_once(g, shop::AllFinds, 50);
    g.card = find + 1;
  }
  g.early = false;
}

static bool sail_on(Game &g, float s) {  // true when he is back
  g.trip -= s;
  if (g.place == NOWHERE && !g.early && g.trip <= g.span * (flies(g) ? .75f : .25f)) {
    const bool seen = flies(g) && g.l.cities >> (g.way[1] - CITY) & 1;  // the new one, if only one is
    g.place = g.way[!seen && rnd(g) < .5f];
  }  // you did not say
  if (g.trip > 0) return false;
  land(g);
  return true;
}

void elapse(Game &g, float seconds, int hour) {
  if (!(seconds > 0)) return;
  if (g.screen == Screen::Eggs || g.screen == Screen::Hatch) return;  // nobody there yet
  end_scene(g);
  goodbye(g);  // it was a visit all the same
  g.dance = g.taught = g.toy_t = g.pet_t = g.hobby_t = g.party = g.shoot = g.print_t = 0;
  g.aside = Aside::None;
  g.hold_b = -1;
  g.roll -= seconds;
  g.feast = false;
  g.full = g.stuffed = 0;
  for (auto &a : g.apples) a.thrown = false;
  g.errand = Go::None;
  pack_up(g);
  if (journey::active(g)) {
    const double was = g.life;
    g.life += std::min(seconds, 60 * 24 * HOUR);
    older(g, was);
    journey::advance(g, seconds, true);
    return;
  }
  journey::advance(g, seconds, true);
  if (g.trip > 0 && seconds > g.trip) {  // he came back meanwhile
    const float rest = seconds - g.trip;
    elapse(g, g.trip, ((hour - int(std::ceil(std::min(rest, 60 * 24 * HOUR) / HOUR))) % 24 + 24) % 24);
    return elapse(g, rest, hour);
  }
  const double was = g.life;
  g.life += std::min(seconds, 60 * 24 * HOUR);  // a clock set wrong does not make him ancient
  older(g, was);
  for (float left = std::min(seconds, AWAY_MAX); left > 0; left -= 600) {
    const bool night = pet_night(((hour - int(std::ceil(left / HOUR))) % 24 + 24) % 24);
    live(g, std::min(left, 600.f), night);
    if (want(g) == Want::Rest) g.nap = true;
    if (!night && !g.nap)
      for (float *v : {&g.hunger, &g.fun, &g.love}) if (*v > SELF) {
        *v = cared(g, v);
        if (v == &g.hunger) count(g.cooked);
      }
  }
  if (g.trip > 0) {
    for (float *v : {&g.hunger, &g.energy, &g.fun, &g.love, &g.lonely}) *v = std::min(*v, SNUG);
    g.nap = false;
    if (!sail_on(g, seconds)) return;
  }
  family(g, true);
  // Offline life simulator: when off for 30+ min, pick a memorable activity he did in the meantime!
  g.away_note[0] = 0;
  if (seconds >= 1800 && !pet_night(hour)) {
    stir_rng(g, g.id ^ uint32_t(seconds) ^ uint32_t(hour * 2654435761u));
    const uint8_t last_act = activity::pick(g.rng, hour);
    snprintf(g.away_note, sizeof g.away_note, "%s", activity::info(last_act).note);
  }
  if (pet_night(hour) || g.nap) put(g, true, BED);
  else if (seconds > 600) {  // he did not stand still
    const bool in = rnd(g) < .5f;
    put(g, in, lo(in) + rnd(g) * (hi(in) - lo(in)));
  }
}

void welcome(Game &g, float away, int hour) {
  if (g.screen != Screen::Island || away < 600) return;
  if (journey::active(g)) {
    if (journey::now(g).night) g.smile = 2;
    else { g.greet = 2.5f; say(g, Sound::Hello); }
    return;
  }
  const bool sleeps = pet_night(hour) || g.nap;
  if (away >= AWAY_MAX) { g.sulk = 10; g.grass = 1; }  // asleep, it sulks when it wakes
  else if (!sleeps && g.moods && g.bond < UNLOVED) emote(g, Emote::Tear, "oh. you.");  // he does not run to you
  else if (!sleeps) {
    g.greet = 2.5f;
    say(g, Sound::Hello);
    if (g.away_note[0]) emote(g, Emote::Star, g.away_note);
    else react(g, Event::Hello);
    // Chance to catch him doing stuff when turning the screen on!
    if (away >= 1800 && rnd(g) < .65f) {
      const int pick = int(rnd(g) * 3.99f);
      if (pick == 0) { put(g, true, STOVE); g.doing = 8.f; }
      else if (pick == 1) { put(g, true, SOFA); g.doing = 8.f; }
      else if (pick == 2) { g.dance = 4.f; }
      else { play(g, Hobby::Paint); }
    }
  }
  if (sleeps) g.smile = 2;
}

bool inner::walk(Game &g, float to, float speed, float dt) {  // true when there
  const float pace = (has_quirk(g, Quirk::Bouncy) ? 1.35f : has_quirk(g, Quirk::Dawdler) ? .65f : 1.f) * (g.buzz_t > 0 ? 1.35f : 1.f);
  const float d = to - g.x, step = speed * pace * dt;
  if (std::fabs(d) <= step) { g.x = to; return true; }
  g.dir = d > 0 ? 1 : -1;
  g.x += g.dir * step;
  g.moving = true;
  return false;
}
bool inner::reach(Game &g, bool inside, float x, float speed, float dt) {  // through the door if need be
  if (g.inside == inside) return walk(g, x, speed, dt);
  if (walk(g, g.inside ? DOOR : HUT, speed, dt)) g.door = DOOR_TIME;
  return false;
}
static void wander(Game &g, float centre, float range, float speed, float pause, float dt) {
  if (std::fabs(g.goal - centre) > range) g.goal = centre;
  if (!walk(g, g.goal, speed, dt) || (g.wait += dt) < pause) return;
  g.wait = 0;
  g.goal = std::clamp(centre + (rnd(g) * 2 - 1) * range, lo(g.inside), hi(g.inside));
}

bool together(const Game &g) {
  const bool friendly = g.guest > 1 && g.who != NOBODY && g.guest_in == g.inside;
  return (friendly || mated(g)) && !on_date(g) && !g.asleep && !g.nap && g.temper < WANTS && g.door <= 0 && g.errand == Go::None && g.trip <= 0 &&
         g.scene == Scene::None && g.screen == Screen::Island && !g.boards;
}
static bool friend_here(const Game &g) { return g.guest > 1 && g.who != NOBODY && g.guest_in == g.inside; }
bool comes_along(const Game &g) { return friend_here(g) && g.temper < WANTS && !g.asleep && !g.nap; }
// painting is indoors: a friend outside comes in for it, and goes out again after
void door_for_friend(Game &g) {
  const bool painting = g.hobby == Hobby::Paint && g.hobby_t > 0 && g.inside;
  if (painting && !g.led_in && g.guest > 1 && g.who != NOBODY && !g.guest_in) {
    g.led_in = g.guest_in = true;
    g.guest_x = DOOR;
  } else if (!painting && g.led_in) {
    g.led_in = g.guest_in = false;
    g.guest_x = HUT;
  }
}
void stand_by(Game &g, float dt) {
  if (!comes_along(g)) return;
  const float to = g.x - 34 < lo(g.inside) ? g.x + 34 : g.x - 34;
  g.guest_x += std::clamp(to - g.guest_x, -90 * dt, 90 * dt);
}
float buddy_x(const Game &g) { return friend_here(g) ? g.guest_x : g.mate_x; }
static void start_play(Game &g, Play p, bool yours) {
  g.play = p;
  g.play_yours = yours;
  g.play_t = p == Play::Pass ? 6 : 4;
  g.play_from = g.x;
  g.play_gap = buddy_x(g) - g.x;
  g.doing = g.hobby_t = 0;
}

static void use(Game &g, const Input &in) {
  const int item = g.item[int(g.tool)], like = taste(g, g.tool, item);
  switch (g.tool) {
    case Tool::Apple:
      if (g.asleep && !g.nap) {  // for the morning
        if (Apple *a = drop(g, g.x + g.dir * 45, 20)) a->kind = uint8_t(item);
        break;
      }
      if (g.stuffed > 0) { g.refuse = 1.4f; say(g, Sound::No); react(g, Event::Refused); break; }
      teach(g, like);
      look_up(g, 110);
      if (Apple *a = drop(g, g.x + g.dir * 14, 90)) { a->kind = uint8_t(item); a->thrown = true; a->vx = g.dir * 95; a->vy = -80; react(g, Event::Food); }
      break;
    case Tool::Hand:
      if (g.asleep) { g.smile = 2; break; }
      g.pet_t = 1.5f;
      add(g.temper, -50);  // a pat calms him, whatever pat it is
      if (g.energy > WANTS) g.nap = true;  // and tucks him in
      tree::feed(g, tree::Feed(int(tree::Feed::Pat) + item));
      g.petting = uint8_t(item);
      count(g.petted);
      g.touched = true;
      if (like < 0) { say(g, Sound::No); react(g, Event::Meh); break; }
      g.heart = like ? 2.5f : 1.5f;
      if (g.love >= 20) shop::earn(g, in, shop::Care);
      add(g.love, like ? -40 : -25);
      company(g, 30, like ? 5 : 3);
      teach(g, like);
      react(g, g.sour && has_quirk(g, Quirk::Grumpy) ? Event::Grump : Event::Petted);
      say(g, g.emote == Emote::Music ? Sound::Sing : Sound::Purr);
      g.sour = false;
      break;
    case Tool::Ball:
      if (g.asleep && !g.nap) { g.smile = 2; break; }
      if (g.ball.on || g.door > 0 || g.play != Play::None) break;
      if (g.moods && g.temper >= WANTS) { g.refuse = 1.4f; say(g, Sound::No); emote(g, Emote::Angry, "no!"); break; }
      teach(g, like);
      tree::feed(g, tree::Feed(int(tree::Feed::Ball) + item));
      look_up(g, 130);
      g.touched = true;
      if (like >= 0) company(g, 20, 2);
      if (item == 0 && together(g)) { start_play(g, Play::Pass, true); say(g, Sound::Yip); react(g, Event::Toy); break; }
      if (item == 0) {
        g.ball = {g.x + g.dir * 14, 90, g.dir * 130.f, -80, g.x, true, false};
        react(g, Event::Toy);
        break;
      }
      g.toy = uint8_t(item);
      g.toy_t = like < 0 ? 2 : 8;
      if (like < 0) { say(g, Sound::No); react(g, Event::Meh); break; }
      add(g.fun, like ? -35 : -20);
      if (like) g.heart = 1.5f;
      if (together(g)) share(g);
      say(g, item == 3 ? Sound::Dance : Sound::Yip);
      react(g, Event::Toy);
      break;
  }
}

static void dance(Game &g) {
  tree::feed(g, tree::Feed::Dance);
  g.dance = 5;
  g.doing = 0;
  say(g, Sound::Dance);
}

static void land_fish(Game &g);
static void pull(Game &g) {  // one press, one heave; the third lands it
  if (g.pull_t > .35f) return;
  g.pull_t = .7f;
  g.bite = std::max(g.bite, 1.f);
  if (++g.pulls < 3) { say(g, Sound::Bite); return; }
  g.pull_t = 0;
  land_fish(g);
}

static void land_fish(Game &g) {
  static constexpr float KINDS[5][4] = {{.7f, .3f}, {.4f, .35f, .25f}, {.2f, .3f, .35f, .15f}, {.2f, .3f, .35f, .15f}, {.2f, .3f, .35f, .15f}};
  float r = rnd(g);
  int kind = 0;
  for (int i = 0; i < 4; i++) {
    const float p = KINDS[island_level(g)][i];
    if (p == 0) break;
    kind = i;
    if ((r -= p) < 0) break;
  }
  const bool first = !(g.trophies >> kind & 1);
  g.trophies |= 1 << kind;
  g.haul = kind + 1;
  g.haul_t = HAUL;
  g.heart = 1.2f;
  count(g.caught);
  tree::feed(g, tree::Feed::Fish);
  Input dummy{}; dummy.dated = false;
  shop::earn(g, dummy, shop::Fish, first ? 10 : 0);
  add(g.hunger, -10);
  add(g.fun, -15);
  if (first) g.shoot = .8f;  // he wants a picture of that
  say(g, first ? Sound::Gift : Sound::Proud);
  g.touched = true;
  g.casts--;
  cast(g);
}

static void go(Game &g, const Input &in) {
  g.tools = 0;
  if (g.pick == Go::Album) {  // also while he sleeps
    if (in.photos > 0) { g.screen = Screen::Album; g.page = 0; }
    return;
  }
  if (g.pick == Go::Buddy) {  // also while he sleeps
    if (in.claude != Claude::Off) g.screen = Screen::Buddy;
    return;
  }
  if (g.asleep) { g.smile = 2; return; }
  if (!can(g, in, g.pick)) return;
  const bool tired = g.stuffed > 0 || pet_night(in.hour) || g.nap || want(g) == Want::Rest;
  if (tired || (in.sky == Sky::Storm && outdoors(g, g.pick))) {
    g.refuse = 1.4f;
    say(g, Sound::No);
  } else if (g.pick == Go::Party) {
    if (g.party == 0) { g.errand = Go::None; pack_up(g); feast(g); }
  } else if (g.pick == Go::Date) {
    g.errand = Go::None;
    g.hobby_t = g.dance = 0;
    pack_up(g);
    visit(g, false, g.l.sweet);
    if (!on_date(g)) { g.refuse = 1.4f; say(g, Sound::No); }
  } else if (g.pick == Go::Guitar) {
    if (g.hobby_t == 0 || g.hobby != Hobby::Guitar) { pack_up(g); play(g, Hobby::Guitar, in.own); }
  } else if (g.pick != Go::Dance) {
    g.hobby_t = 0;
    if (g.door == 0 || g.pick != Go::Door) g.errand = g.pick;
  } else if (g.dance == 0) {
    g.hobby_t = 0;
    dance(g);
  }
}

static void things_move(Game &g, const Input &in, float dt) {
  for (auto &ap : g.apples) {
    if (!ap.on) continue;
    if (ap.y < GROUND) {
      if (ap.thrown) ap.vy += 260 * dt;
      ap.y = std::min(GROUND, ap.y + (ap.thrown ? ap.vy : 90) * dt);
      ap.x = std::clamp(ap.x + ap.vx * dt, lo(ap.in), hi(ap.in));
    }
    else ap.x = std::clamp(ap.x + in.tilt * 30 * dt, lo(ap.in), hi(ap.in));
  }
  Ball &b = g.ball;
  if (!b.on || b.held) return;
  b.vy += 260 * dt;
  b.y += b.vy * dt;
  if (b.y > GROUND) { b.y = GROUND; b.vy *= -.5f; }
  b.vx -= b.vx * std::min(1.f, 1.1f * dt);
  b.x = std::clamp(b.x + b.vx * dt, lo(g.inside), hi(g.inside));
}

static float *feeds(Game &g, float spot) {  // what each place at home is good for
  return spot == STOVE ? &g.hunger : spot == SOFA ? &g.fun : spot == FIRE ? &g.love : nullptr;
}

static tree::Feed spot_feed(float x) {
  return x == SOFA ? tree::Feed::Sofa : x == FIRE ? tree::Feed::Fire : x == SHELF ? tree::Feed::Shelf : tree::Feed::Stove;
}

// What his tree is fondest of takes the most of his free time.
static bool favourite(Game &g, const Input &in) {
  using namespace tree;
  struct Fond { uint8_t twig; Go go; float spot; };
  static constexpr Fond ALL[] = {
      {id::dancing, Go::Dance, 0}, {id::fishing, Go::Fish, 0}, {id::painting, Go::Paint, 0}, {id::gardening, Go::Garden, 0},
      {id::kites, Go::Kite, 0}, {id::guitar, Go::Guitar, 0}, {id::stargazing, Go::Stars, 0}, {id::sofa, Go::None, SOFA},
      {id::fire, Go::None, FIRE}, {id::shelf, Go::None, SHELF}, {id::stove, Go::None, STOVE}};
  float w[sizeof ALL / sizeof *ALL], all = 0;
  int top = 0;
  for (size_t i = 0; i < sizeof ALL / sizeof *ALL; i++) {
    const Fond &f = ALL[i];
    int s = strength(g, f.twig);
    const bool may = f.go == Go::None ? g.inside : can(g, in, f.go) && !(in.sky == Sky::Storm && outdoors(g, f.go));
    s = may && s > 0 ? s : 0;
    top = std::max(top, s);
    all += w[i] = float(s) * s * s;
  }
  if (top < 20 || rnd(g) >= .7f * top * top / 1e4f) return false;
  float r = rnd(g) * all * .999f;
  size_t k = 0;
  while (k < sizeof ALL / sizeof *ALL - 1 && (r -= w[k]) >= 0) k++;
  const Fond &f = ALL[k];
  if (f.go == Go::None) g.goal = f.spot;
  else if (f.go == Go::Dance) dance(g);
  else if (f.go == Go::Fish) { g.errand = Go::Fish; g.solo = true; }
  else g.errand = f.go;
  return true;
}

static void idle(Game &g, const Input &in, float dt) {  // content: he comes and goes as he likes
  if (in.hour >= 8 && in.hour < 12 && in.sky != Sky::Storm && can(g, in, Go::School)) { g.errand = Go::School; return; }
  if (g.inside && in.sky == Sky::Storm) g.cross = false;
  if (g.cross) { reach(g, !g.inside, 0, 28, dt); return; }
  if (!walk(g, g.goal, 28, dt)) return;
  if (g.inside && g.wait == 0 && (feeds(g, g.x) || g.x == SHELF)) { tree::feed(g, spot_feed(g.x)); g.doing = 6 + rnd(g) * 6; g.care = false; g.wait = 3; return; }
  if ((g.wait += dt) < (has_quirk(g, Quirk::Bouncy) ? 2 : has_quirk(g, Quirk::Dawdler) ? 4.5f : 3)) return;
  g.wait = 0;
  if (favourite(g, in) || pastime(g, in)) return;
  const float out = liking(g, Act::Out);
  if (g.inside) {
    static constexpr float SPOTS[] = {SOFA, FIRE, SHELF, STOVE};
    float w[int(Act::Count)];
    float all = 1;  // 1: somewhere in the room
    for (int i = 0; i < int(Act::Count); i++) {
      const Act a = Act(i);
      const float base = a == Act::Out ? in.sky == Sky::Storm ? 0 : in.sky == Sky::Rain ? .3f : 1.5f : a == Act::Dance ? .5f : 1;
      all += w[i] = base * liking(g, a);
    }
    float r = rnd(g) * all;
    int k = 0;
    while (k < int(Act::Count) && (r -= w[k]) >= 0) k++;
    if (k < 4) g.goal = SPOTS[k];
    else if (Act(k) == Act::Out) g.cross = in.sky != Sky::Storm;
    else if (Act(k) == Act::Dance) dance(g);
    else g.goal = DOOR + rnd(g) * (BED - DOOR);
  } else {
    const float r = rnd(g);
    g.cross = r < (in.sky == Sky::Rain ? .35f : .08f / out);
    if (!g.cross && r > 1 - .04f * liking(g, Act::Dance)) { dance(g); return; }
    g.goal = std::clamp(g.x + (rnd(g) * 2 - 1) * 100, LEFT, RIGHT);
  }
}

float inner::beside(const Game &g, float x) {  // where a friend stands, on the side he looks to if there is room
  const float at = x + g.dir * 46;
  return at < lo(g.inside) || at > hi(g.inside) ? x - g.dir * 46 : at;
}

// A game for two; true while it has him busy.
static bool play_step(Game &g, const Input &in, float dt) {
  const bool friendly = friend_here(g);
  if (g.play == Play::None) {  // left to themselves, now and then one of them starts
    if (!together(g) || pet_night(in.hour) || g.ball.on || g.dance > 0 || g.toy_t > 0 || g.hobby_t > 0 || g.doing > 0 || want(g) != Want::None) return false;
    if (friendly ? g.began || g.guest > 30 || g.guest < 12 : (g.itch += dt) < 300) return false;
    g.began = true;
    g.itch = 0;
    start_play(g, int(g.t) % 2 ? Play::Chase : Play::Pass, false);
  }
  if (!together(g)) { g.play = Play::None; return false; }
  g.front = false;
  g.goal = g.x;
  g.dir = g.play_gap > 0 ? 1 : -1;
  if (g.play == Play::Chase) {
    const float way = g.play_from > (lo(g.inside) + hi(g.inside)) / 2 ? -70 : 70;
    walk(g, std::clamp(g.play_from + (g.play_t > 2 ? way : 0), lo(g.inside), hi(g.inside)), 55, dt);
    if (friendly) g.guest_x = std::clamp(g.x + g.play_gap, lo(g.inside), hi(g.inside));
  }
  if ((g.play_t -= dt) > 0) return true;
  const Play was = g.play;
  g.play = Play::None;
  g.heart = 1.2f;
  say(g, Sound::Yip);
  if (!g.play_yours) { add(g.fun, -10); return false; }
  g.touched = true;
  share(g);
  if (was == Play::Pass) {
    add(g.fun, -30);
    count(g.fetched);
    body(g, -3, 6);
    shop::earn(g, in, shop::Fetch);
    react(g, Event::Fetched);
  }
  return false;
}

static void act(Game &g, const Input &in, float dt) {
  if (play_step(g, in, dt)) return;
  Ball &b = g.ball;
  if (b.on) {
    g.doing = g.hobby_t = 0;
    if (!b.held) {
      if (walk(g, b.x, g.stuffed > 0 ? 28 : 75, dt)) b.held = true;
    } else if (walk(g, b.home, g.stuffed > 0 ? 25 : 60, dt)) {
      b.on = b.held = false;
      g.goal = g.x;
      g.heart = 1.2f;
      add(g.fun, -30);
      count(g.fetched);
      body(g, -3, 6);
      shop::earn(g, in, shop::Fetch);
      say(g, Sound::Yip);
      react(g, Event::Fetched);
      g.touched = true;
    }
    return;
  }
  Apple *food = nullptr;
  for (auto &ap : g.apples)
    if (tasty(g, ap) && (ap.thrown || ap.y >= GROUND) && (!food || std::fabs(ap.x - g.x) < std::fabs(food->x - g.x))) food = &ap;
  if (food) {
    g.doing = g.hobby_t = 0;
    if (walk(g, food->x, food->thrown ? 70 : g.hunger > 75 ? 18 : 28, dt) && food->y >= GROUND) eat(g, in, *food);
    return;
  }
  if (g.toy_t > 0) { g.front = true; g.goal = g.x; return; }  // busy with a toy
  if (pet_night(in.hour)) { g.doing = g.hobby_t = 0; g.errand = Go::None; pack_up(g); reach(g, true, BED, 24, dt); return; }
  if (g.errand != Go::None) {
    g.doing = 0;
    if (in.sky == Sky::Storm && outdoors(g, g.errand)) { g.errand = Go::None; g.refuse = 1.4f; say(g, Sound::No); }
    else if (g.errand == Go::Door) reach(g, !g.inside, 0, 45, dt);
    else if (g.errand == Go::Boat) { if (reach(g, false, JETTY, 45, dt)) sail(g, false); }
    else if (g.errand == Go::Trip) { if (reach(g, false, PLANE, 45, dt)) sail(g, true); }
    else if (g.errand == Go::Holiday) {
      if (reach(g, false, PLANE, 45, dt)) {
        int pl = 0;
        for (int i = 0; i < journey::PLACES; i++) if (!(g.journey.souvenirs >> i & 1)) { pl = i; break; }
        if (g.journey.souvenirs == ((1u << journey::PLACES) - 1u)) pl = int(rnd(g) * (journey::PLACES - .01f));
        journey::start(g, in, pl, 3 + int(rnd(g) * 4.99f));
      }
    }
    else if (g.errand != Go::Fish) run_errand(g, dt);
    else if (reach(g, false, POND, 45, dt)) {
      g.errand = Go::None;
      g.casts = 3;
      cast(g);
      if (comes_along(g)) share(g);
    }
    return;
  }
  if (g.stuffed > 0) { g.front = true; g.goal = g.x; g.doing = 0; return; }  // on his bottom
  if (g.hobby_t > 0) {
    if (in.sky == Sky::Storm && !g.inside) g.hobby_t = 0;
    else return playing(g, dt);
  }
  if (g.casts > 0 && in.sky == Sky::Storm) pack_up(g);
  if (g.casts > 0 || g.lost > 0) {
    g.doing = 0;
    g.goal = POND;
    if (!reach(g, false, POND, 45, dt)) return;
    g.dir = 1;
    stand_by(g, dt);
    if (g.haul_t > 0 || g.lost > 0) return;
    if (g.bite > 0) {
      if ((g.bite -= dt) <= 0) { g.casts--; cast(g); g.lost = LOST; say(g, Sound::No); react(g, Event::LostFish); }  // it got away
    } else if ((g.line -= dt) <= 0) {
      if (g.solo) return land_fish(g);  // by himself nothing gets away
      g.bite = BITE;
      say(g, Sound::Bite);
    }
    return;
  }
  if (g.guest > 0 && g.guest_in == g.inside) {
    g.doing = 0;
    if (std::fabs(g.guest_x - g.x) < 40 || std::fabs(g.guest_x - g.x) > 52) g.goal = beside(g, g.guest_x);
    if (g.x != g.goal && !walk(g, g.goal, 45, dt)) return;
    g.dir = g.guest_x > g.x ? 1 : -1;
    add(g.love, -dt / 2);
    add(g.fun, -dt / 2);
    if (want(g) == Want::None) g.chat = std::min(g.chat, 7.f);  // they have a lot to say
    if (g.heart == 0 && std::fmod(g.guest, 15.f) < dt) g.heart = 1.2f;
    return;
  }
  if (g.doing > 0) {
    float *v = g.care ? feeds(g, g.x) : nullptr;
    if (v) add(*v, -dt * (100 - CARED) / CARE_TIME);
    g.doing = v && *v <= cared(g, v) ? 0 : std::max(0.f, g.doing - dt);
    static constexpr float SPOTS[] = {SOFA, FIRE, SHELF, STOVE};
    for (int i = 0; i < 4; i++) if (g.inside && g.x == SPOTS[i]) act_seen(g, Act(i));
    if (g.doing == 0 && g.inside && g.x == STOVE) { count(g.cooked); tree::feed(g, tree::Feed::Cook); }
    g.dir = 1;
    return;
  }
  const Want w = want(g);
  if (w == Want::Rest) g.nap = true;
  if (g.nap) { reach(g, true, BED, 24, dt); return; }
  for (float spot : {STOVE, SOFA, FIRE})
    if (w != Want::None && *feeds(g, spot) > SELF && *feeds(g, spot) == std::max({g.hunger, g.fun, g.love})) {
      if (reach(g, true, spot, 28, dt)) { g.doing = CARE_TIME; g.care = true; g.goal = g.x; }
      return;
    }
  if (in.sky == Sky::Storm && !g.inside) { reach(g, true, DOOR, 45, dt); return; }
  switch (w) {
    case Want::Food: wander(g, g.inside ? STOVE : TREES[g.x > (TREES[0] + TREES[1]) / 2], 28, 28, 3, dt); break;  // waits where food comes from
    case Want::Play: wander(g, std::clamp(g.x, lo(g.inside) + 80, hi(g.inside) - 80), 80, 55, .3f, dt); break;
    case Want::Love: g.front = true; g.goal = g.x; break;  // stands and looks at you
    default:
      if (in.claude != Claude::Working) { idle(g, in, dt); break; }
      g.work = g.front = true;  // he works along
      g.cross = false;
      g.goal = g.x;
  }
}

static void earn(Game &g, const Input &in) {  // one thing at a time for the shelf
  if (g.found > 0) return;
  const struct { Keep k; bool now; } all[] = {
      {Keep::Apple, g.fed >= 10}, {Keep::Ball, g.fetched >= 10}, {Keep::Heart, g.petted >= 20},
      {Keep::Storm, in.sky == Sky::Storm}, {Keep::Snow, in.sky == Sky::Snow},
      {Keep::Photo, g.life >= 7 * 86400}, {Keep::Star, g.life >= 30 * 86400}};
  for (auto &e : all)
    if (e.now && !(g.kept >> int(e.k) & 1)) {
      g.kept |= 1 << int(e.k);
      g.gift = e.k;
      g.found = 3;
      g.touched = true;
      say(g, Sound::Gift);
      return;
    }
}

static void speak(Game &g, bool night, float dt) {  // awake only
  g.chat -= has_quirk(g, Quirk::Chatterbox) ? 2 * dt : dt;
  if (g.sound != Sound::None || g.talk > 0) return;
  if (night) {
    if (!g.goodnight) say(g, Sound::Night);
    g.goodnight = true;
    return;
  }
  const Feeling f = feeling(g);
  if (f == Feeling::Angry || f == Feeling::Sad || f == Feeling::Lonely) {  // the ones with no want behind them
    if (f != g.felt || g.chat <= 0) {
      g.felt = f;
      g.chat = 25;
      if (f == Feeling::Angry) emote(g, Emote::Angry, "hmph!");
      else emote(g, Emote::Tear, f == Feeling::Sad ? "so sad" : "miss you");
      say(g, f == Feeling::Angry ? Sound::No : Sound::Lonely);
    }
    return;
  }
  g.felt = f;
  const Want w = want(g);
  const bool fresh = w != g.said;
  g.said = w;
  if (w == Want::None) {
    if (g.chat <= 0) say(g, Sound::Chat);
    if (g.chat <= 0 || fresh) g.chat = (20 + rnd(g) * 20) * pace(g, Gene::Manners, 1);
  } else if (fresh || g.chat <= 0) {
    static constexpr Sound SAYS[] = {Sound::None, Sound::Hungry, Sound::Tired, Sound::Bored, Sound::Lonely};
    say(g, SAYS[int(w)]);
    g.chat = 25;
  }
}

static void letters(Game &g, const Input &in, bool quiet) {  // he tells you once
  if (in.unread <= g.heard) g.heard = in.unread;
  else if (!quiet && g.sound == Sound::None && g.talk <= 0) { g.heard = in.unread; say(g, Sound::Mail); }
}
static void colleague(Game &g, const Input &in, bool quiet, float dt = 0) {  // Claude, on your computer
  g.work = false;
  if (in.claude == Claude::Working) g.claude_work_t += dt;
  if (in.claude == g.claude) return;
  const bool ask = in.claude == Claude::Waiting, done = in.claude == Claude::Done;
  if (g.claude == Claude::Waiting && in.claude != Claude::Waiting) shop::earn(g, in, shop::ClaudeWait);
  if (done && g.claude_work_t >= 30.f) { shop::earn(g, in, shop::ClaudeDone); g.claude_work_t = 0; }
  else if (done || in.claude == Claude::Off || in.claude == Claude::Idle) g.claude_work_t = 0;
  if ((ask || done) && !quiet) {
    if (g.sound != Sound::None || g.talk > 0) return;  // in a moment
    if (done) g.cheer = 2;
    say(g, ask ? Sound::Ask : Sound::Happy);
  }
  g.claude = in.claude;
}
static void open_mail(Game &g) { g.screen = Screen::Mail; g.page = 0; }

static void sea_update(Game &g, const Input &in, float dt, bool night, bool a, bool b, bool c) {
  const bool was = asking(g);
  for (float *v : {&g.hunger, &g.energy, &g.fun, &g.love}) *v = std::min(*v, SNUG);
  g.nap = false;
  g.asleep = night;
  if (was && (b || c)) {
    g.place = g.way[c];
    g.touched = true;
    if (!night) say(g, Sound::Happy);
  } else if (c && !g.early) {  // the only way to go is home
    g.going = true;
    g.tools = 3;
  } else if (a && g.tools > 0) {
    g.tools = 0;
    call_home(g);
  } else if (a && in.mail && !was) {
    open_mail(g);
  } else if (a && !night && in_town(g)) {
    g.snap = .6f;
    g.l.photo = 1;
    g.touched = true;
    g.shoot = .3f;
    say(g, Sound::Gift);
  } else if (b && !night && in_town(g) && (g.place == CITY || g.place == CITY + 1)) {
    place::enter(g, uint8_t(g.place - CITY));
  } else if (a || b) {  // he waves
    if (night) g.smile = 2;
    else { g.heart = 1.5f; say(g, Sound::Happy); }
  }
  g.trip = std::max(.01f, g.trip - in.steps * 2.f);  // your legs, his boat
  if (sail_on(g, dt)) { if (!night) say(g, Sound::Gift); }
  else if (!was && asking(g) && !night) say(g, Sound::Ask);
  letters(g, in, night);
  colleague(g, in, night);
}

float aside_length(Aside a) {
  static constexpr float LEN[] = {0, 3, 4, 5, 4, 6, 2.4f, 1.8f, 3, 3};
  return LEN[int(a)];
}
static void begin(Game &g, Aside a) {
  g.aside = a;
  g.aside_t = aside_length(a);
  g.goal = g.x;
  if (a != Aside::Dizzy) g.last_aside = a;
}
// All is well and nothing to do: a small show. True while it lasts.
static bool shows(Game &g, float dt, bool night) {
  if (g.aside != Aside::None) return true;
  g.roll -= dt;
  if (night || want(g) != Want::None || g.near > 0 || g.tools > 0 || g.errand != Go::None || g.casts > 0 || g.lost > 0 || g.haul_t > 0 || g.guest > 0 ||
      g.doing > 0 || g.hobby_t > 0 || g.stuffed > 0 || after(g) || g.talk > 0 || g.smile > 0 || g.found > 0 || g.dance > 0 || g.work || (g.notice -= dt) > 0) return false;
  g.notice = (25 + rnd(g) * 25) * pace(g, Gene::Manners, 2);
  if (g.roll <= 0) {  // a memory
    g.roll = 7200;
    begin(g, Aside::Camera);
    g.shoot = 1.5f;
    return true;
  }
  Aside a = Aside(1 + int(rnd(g) * 6));
  const uint32_t own = gene(g, Gene::Manners);  // and one he likes best
  if (own && int(g.t * 7) % 3 == 0) a = Aside(1 + dice(own, 3) % 6);
  if (a == g.last_aside || (a == Aside::Butterfly && g.inside)) a = a == Aside::Wave ? Aside::Knock : Aside::Wave;
  begin(g, a);
  if (a == Aside::Wave || a == Aside::Knock) say(g, Sound::Hello);
  return true;
}

// The ground leans and he slides. True while it has him.
static bool slides(Game &g, const Input &in, float dt) {
  if (after(g)) { g.slide = 0; return false; }  // he digs his heels in
  if (g.casts > 0 || g.lost > 0 || (g.hobby_t > 0 && g.hobby == Hobby::Kite)) { g.slide = 0; return false; }  // both use the tilt or stay put
  const float want = in.tilt * 110, most = (in.tilt == 0 ? 200 : 160) * dt;
  g.slide += std::clamp(want - g.slide, -most, most);
  if (g.slide == 0 && in.tilt == 0) return false;
  g.doing = g.hobby_t = 0;
  if (g.aside != Aside::Dizzy && g.aside != Aside::Camera) g.aside = Aside::None;
  g.x += g.slide * dt;
  if (g.x <= lo(g.inside) || g.x >= hi(g.inside)) {
    g.x = std::clamp(g.x, lo(g.inside), hi(g.inside));
    if (std::fabs(g.slide) > 50) { begin(g, Aside::Dizzy); say(g, Sound::No); react(g, Event::Bumped); cross(g, 12, 1); }  // bump
    g.slide = 0;
  }
  g.goal = g.x;
  if (g.slide != 0) g.dir = g.slide > 0 ? 1 : -1;
  return true;
}

static void journey_update(Game &g, const Input &in, float dt, bool a, bool b, bool c) {
  const journey::Moment m = journey::now(g);
  const bool night = m.night;
  const bool ask = journey::asking_choice(g);
  g.asleep = night;
  g.nap = m.kind == journey::Nap;
  if (ask && (b || c)) {
    journey::choose(g, c ? 1 : 0);
    if (!night) say(g, Sound::Happy);
  } else if (c && g.journey.active == 1) {
    g.going = true;
    g.tools = 3;
  } else if (a && g.tools > 0) {
    g.tools = 0;
    call_home(g);
  } else if (a && in.mail && !ask) {
    open_mail(g);
  } else if (a) {
    g.snap = .6f;
    journey::snap(g, true);
    g.heart = 1.5f;
    if (!night) say(g, Sound::Snap);
  } else if (b) {
    if (night) g.smile = 2;
    else { emote(g, Emote::Star, m.caption); say(g, Sound::Chat); }
  }
  journey::advance(g, dt, false);
  letters(g, in, night);
  colleague(g, in, night);
}

// The bottom button's menu, moved as the tools' is: C goes round a level, A goes in, does it, or leaves by the arrow.
static void step_go(Game &g, const Input &in) {
  if (g.tools <= 0 || !g.going) {
    g.sub = g.back = false;
    g.sweep = 0;
    if (!can(g, in, g.pick)) g.pick = Go::Door;
  } else {
    Go in_group[int(Go::Count)];
    const Group group = group_of(g.pick);
    if (!g.sub) {
      row(g, in, Group((int(group) + 1) % int(Group::Count)), in_group);
      g.pick = in_group[0];
    } else {
      const int n = row(g, in, group, in_group), at = int(std::find(in_group, in_group + n, g.pick) - in_group);
      if (g.back || at >= n) g.back = false, g.pick = in_group[0];
      else if (at == n - 1) g.back = true;  // round to the arrow
      else g.pick = in_group[at + 1];
    }
  }
  g.going = true;
  g.tools = 3;
}
static void pick_go(Game &g, const Input &in) {
  if (g.sub && !g.back) return go(g, in);
  g.sub = !g.sub;
  g.back = false;
  g.sweep = SWEEP;
  if (g.sub && !can(g, in, g.pick)) {  // it went while the row was up
    Go in_group[int(Go::Count)];
    row(g, in, group_of(g.pick), in_group);
    g.pick = in_group[0];
  }
  g.tools = 3;
}
// Getting ready for a feast: once a day he carries the box to where it goes. True while he is at it.
static bool boxing(Game &g, const Input &in, bool night, float dt) {
  if (g.carry <= 0) {
    const Feasting f = feasting(in);
    const uint16_t day = uint16_t(in.now.mo * 100 + in.now.d);
    if (!f.up || g.boxed == day || night || in.sky == Sky::Storm || g.eat > 0 || g.refuse > 0) return false;
    g.boxed = day;
    g.carry = 14;
    g.goal = g.inside ? DOOR + 40 : HUT + 40;
  }
  g.front = false;
  if (walk(g, g.goal, 28, dt)) g.carry = std::min(g.carry, 2.f);
  g.carry -= dt;
  return g.carry > 0;
}

// F7: on Easter Sunday he comes across the eggs as you walk him.
static void hunting(Game &g, const Input &in) {
  if (g.inside || in.tilt == 0 || !egg_hunt_on(in)) return;
  const int n = find_egg(g, in.now, g.x);
  if (!n) return;
  static constexpr const char *SAID[EGGS] = {"egg 1 of 5", "egg 2 of 5", "egg 3 of 5", "egg 4 of 5", "all five eggs!"};
  emote(g, Emote::Star, SAID[n - 1]);
  say(g, n == EGGS ? Sound::Gift : Sound::Happy);
  g.touched = true;
}

static void present(Game &g, const Input &in, Feast which, const char *text) {
  give(g, in.now, which);
  g.heart = g.shell_pop = 2.f;
  company(g, 20, 1);
  emote(g, Emote::Love, text);
  say(g, Sound::Gift);
}

static void island_update(Game &g, const Input &in, float dt, bool a, bool b, bool c) {
  const bool night = pet_night(in.hour);
  g.life += dt;
  older(g, g.life - dt);
  if (journey::active(g)) {
    for (float *v : {&g.heart, &g.smile, &g.tools, &g.talk, &g.fade, &g.greet, &g.cheer, &g.snap, &g.emote_t}) *v = std::max(0.f, *v - dt);
    return journey_update(g, in, dt, a, b, c);
  }
  journey::advance(g, dt, false);
  live(g, dt, night);
  door_for_friend(g);
  if (night) g.nap = false;
  else g.goodnight = false;
  if (g.trip > 0) {
    for (float *v : {&g.heart, &g.smile, &g.tools, &g.talk, &g.fade, &g.greet, &g.cheer, &g.snap, &g.emote_t}) *v = std::max(0.f, *v - dt);
    return sea_update(g, in, dt, night, a, b, c);
  }
  if (g.aside != Aside::None && ((g.aside_t -= dt) <= 0 || ((a || b || c) && g.aside != Aside::Camera))) g.aside = Aside::None;
  if (scene_update(g, in, dt, a, b, c)) return;
  if (g.card && (a || b || c)) { g.card = 0; g.touched = true; a = b = c = false; }
  bool busy = g.ball.on;
  for (auto &ap : g.apples) busy |= tasty(g, ap);
  const bool slept = g.asleep, bed = g.inside && g.x == BED && g.door == 0 && !g.ball.on;
  g.asleep = bed && (night || (g.nap && !busy));
  if (g.asleep) g.goodnight = true;
  if (slept && !g.asleep) {
    g.sour = true;
    if (has_quirk(g, Quirk::Grumpy)) react(g, Event::Grump);
    if (!busy) say(g, Sound::Hello);
  }
  if (g.doing <= 0 && g.dance <= 0 && g.hobby_t <= 0) g.praised = false;
  if (g.hobby_t > 0) {  // what he is at can be praised
    g.last_hobby = int8_t(g.hobby);
    if (!g.praised) g.taught = 5;
  }
  if (g.asleep) goodbye(g);
  const bool leaves = g.guest > 0 && g.guest <= dt;
  if (leaves) goodbye(g);
  for (float *v : {&g.eat, &g.heart, &g.refuse, &g.smile, &g.greet, &g.tools, &g.found, &g.talk, &g.fade, &g.haul_t, &g.pull_t, &g.lost, &g.taught, &g.learnt, &g.guest, &g.cheer, &g.stuffed, &g.emote_t, &g.toy_t, &g.pet_t, &g.sweep, &g.shell_pop, &g.undo_t, &g.buzz_t, &g.wild_t, &g.rainbow_t, &g.star_t, &g.wand_t}) *v = std::max(0.f, *v - dt);
  if (g.wild_t <= 0.f) g.wild_critter = -1;
  if (g.gift_box >= 0 && (g.gift_t -= dt) <= 0) shop::open_gift(g);
  if (in.steps > 0) {
    body(g, -in.steps * .01f, in.steps * .01f);
    g.step_acc = uint16_t(std::min(60000, int(g.step_acc) + in.steps));
    while (g.step_acc >= 1000) { g.step_acc -= 1000; shop::earn(g, in, shop::Steps); }
    // Sprint 29.1: Pokéwalker 500-step wild critter encounter
    g.walk_bank = uint16_t(std::min(5000, int(g.walk_bank) + in.steps));
    if (g.walk_bank >= 500 && g.wild_critter < 0 && !g.asleep && !g.inside) {
      g.walk_bank -= 500;
      stir_rng(g, uint32_t(in.steps) ^ uint32_t(in.hour * 37));
      const bool dark_hr = in.hour >= 20 || in.hour < 6;
      const uint8_t idx = dark_hr ? uint8_t((g.rng % 3 == 0) ? 0 : (g.rng % 3 == 1) ? 5 : 11)
                                  : uint8_t(g.rng % CRITTERS);
      g.wild_critter = int8_t(idx);
      g.wild_t = 20.f;
      emote(g, Emote::Wow, CRITTER_NAME[idx]);
      say(g, Sound::Happy);
    }
  }
  // Sprint 29.2: Real Weather & Sky Rares (post-rain rainbow, shooting stars, full-moon visitor)
  if ((g.last_sky == int(Sky::Rain) || g.last_sky == int(Sky::Storm)) && (in.sky == Sky::Clear || in.sky == Sky::Clouds)) {
    g.rainbow_t = 900.f;
    add(g.fun, -8);
  }
  g.last_sky = int8_t(in.sky);
  const bool late_clear = (in.hour >= 22 || in.hour < 4) && in.sky == Sky::Clear && !g.inside && !g.asleep;
  if (late_clear && g.star_t <= 0.f && ((g.rng = g.rng * 1664525u + 1013904223u) % 1200 == 0)) {
    g.star_t = 4.f;
    g.star_x = float(40 + (g.rng % 150));
  }
  g.moon_spirit = in.dated && !g.inside && !g.asleep && (in.hour >= 21 || in.hour < 4) &&
                  moon_phase(in.now) >= 0.45f && moon_phase(in.now) <= 0.55f;
  if (!night && !g.asleep) shop::earn(g, in, shop::Hello);  // first hello of the day (5 shells, once/day)
  if (leaves) { g.heart = 1.5f; if (!night) say(g, Sound::Happy); }
  g.full = std::max(0.f, g.full - .4f * dt);
  letters(g, in, g.asleep || night || g.nap);
  colleague(g, in, g.asleep || night || g.nap, dt);
  g.moving = g.front = false;

  if (g.party > 0 && g.feast && b) {
    feast_over(g);
  } else if (g.casts > 0 && (b || c)) {
    pack_up(g);
  } else if (a && g.lost > 0) {  // let him get up
  } else if ((a || in.flick_yank) && fishing(g)) {
    if (g.bite > 0) pull(g);
  } else if (in.flick_cast && !g.asleep && !g.inside && g.casts == 0 && g.lost == 0 && in.sky != Sky::Storm && g.errand == Go::None) {
    g.errand = Go::Fish;
    say(g, Sound::Chat);
  } else if (c) {  // the first press only shows the groups
    step_go(g, in);
  } else if (a && g.going && g.tools > 0) {
    pick_go(g, in);
  } else if (a && !g.asleep && g.tools == 0 && visitor(g, in) != Feast::None) {
    present(g, in, visitor(g, in), "a present!");
    g.touched = true;
  } else if (a && g.wild_critter >= 0 && g.tools == 0) {
    // Sprint 29.1: befriend wild critter into Critter Dex
    g.critters |= uint16_t(1u << g.wild_critter);
    g.wild_critter = -1;
    g.wild_t = 0.f;
    g.shop.shells = uint16_t(std::min(9999, int(g.shop.shells) + 8));
    g.shell_pop = 2.f;
    g.heart = 2.f;
    emote(g, Emote::Love, "befriended!");
    say(g, Sound::Gift);
    g.touched = true;
  } else if (a && g.star_t > 0.f && g.tools == 0) {
    // Sprint 29.2: wish on a shooting star
    g.wishes = uint8_t(std::min(255, int(g.wishes) + 1));
    g.star_t = 0.f;
    g.shop.shells = uint16_t(std::min(9999, int(g.shop.shells) + 10));
    g.shell_pop = 2.f;
    g.heart = 2.f;
    emote(g, Emote::Star, "made a wish!");
    say(g, Sound::Gift);
    g.touched = true;
  } else if (a && in.mail && g.tools == 0) {
    open_mail(g);
  } else if (a && !b && g.tools == 0) {
    g.tap = 0;  // let go soon: he listens
  } else if (a || b) {
    uint8_t &item = g.item[int(g.tool)];
    const int last = ITEMS[int(g.tool)] - 1;
    if (g.tools == 0 || g.going) g.going = g.sub = g.back = false, g.sweep = 0;
    else if (b) {
      if (!g.sub) g.tool = Tool((int(g.tool) + 1) % 3);
      else if (g.back) g.back = false, item = 0;
      else if (item == last) g.back = true;  // round to the arrow
      else item++;
    } else if (!g.sub || g.back) {  // in, or back out
      g.sub = !g.sub;
      g.back = false;
      g.sweep = SWEEP;
    } else use(g, in);
    g.tools = 3;
  }
  if ((g.jolt_t = std::max(0.f, g.jolt_t - dt)) == 0) g.jolts = 0;
  if (in.pocket) {  // it was a pocket: nothing held against you
    if (g.jolts) cross(g, -18.f * g.jolts, -g.jolts), g.emote_t = 0, g.jolts = 0;
  } else if (in.shake && g.emote_t <= 0 && !g.asleep) {  // the fourth in a few minutes
    react(g, Event::Shaken);
    cross(g, 18, 1);
    if (g.moods) g.jolts++, g.jolt_t = 60;
  }
  things_move(g, in, dt);
  if (g.asleep) { g.carry = 0; g.aside = Aside::None; g.slide = g.emote_t = 0; g.goal = g.x; g.doing = g.talk = g.party = g.dance = g.hobby_t = g.toy_t = g.pet_t = 0; g.feast = false; g.errand = Go::None; pack_up(g); return; }
  if (const Feast f = owed(g, in); f != Feast::None) present(g, in, f, "they came!");
  if (g.door > 0) {
    const float was = g.door;
    g.door = std::max(0.f, was - dt);
    if (was > DOOR_TIME / 2 && g.door <= DOOR_TIME / 2) {
      const float left = g.door;
      const bool own = g.cross && g.inside;
      put(g, !g.inside, g.inside ? HUT : DOOR);
      g.door = left;
      if (own) { act_seen(g, Act::Out); tree::feed(g, tree::Feed::Out); }
    }
    return;
  }
  if (const uint8_t sky = uint8_t(in.sky); sky != g.sky_was) {
    static constexpr tree::Feed BY[] = {tree::Feed::Sun, tree::Feed::None, tree::Feed::None, tree::Feed::Fog, tree::Feed::Rain, tree::Feed::Snow, tree::Feed::Storm};
    g.sky_was = sky;
    tree::feed(g, BY[sky]);
  }
  if (g.invited) visit(g, night, NOBODY);
  company(g, in, dt);
  earn(g, in);
  if (g.dance == 0) speak(g, night, dt);
  if (slides(g, in, dt)) return hunting(g, in);
  if (g.sulk > 0) {
    if ((g.sulk = std::max(0.f, g.sulk - dt)) == 0) { g.hug = 3; say(g, Sound::Happy); }
    return;
  }
  if (g.hug > 0) { g.hug = std::max(0.f, g.hug - dt); g.front = true; return; }
  g.grass = std::max(0.f, g.grass - dt / 60);
  if (g.hold_b > AIM || g.greet > 0 || (g.cheer > 0 && !g.moving && g.casts == 0)) { g.front = true; return; }
  if (g.inside && !night && g.seen < home_level(g)) {  // look what is new
    g.seen = home_level(g);
    g.party = 4;
    g.feast = false;
    note(g, Moment::Grew);
    g.touched = true;
    say(g, Sound::Gift);
  }
  family(g, night);
  if ((g.l.stage < stage(g) || (!g.form && stage(g) >= Grown)) && !night && g.party == 0) celebrate(g);
  if (g.dance > 0) {
    act_seen(g, Act::Dance);
    const float d = g.dance;
    g.dance = std::max(0.f, d - dt);
    if (d > 2.5f && g.dance <= 2.5f) say(g, Sound::Dance);
    if (g.dance == 0) { g.headphones = false; add(g.fun, -15); g.heart = 1.2f; g.touched = true; if (together(g)) share(g); }
    g.front = true;
    return;
  }
  if (in.now.mo == 12 && in.now.d == 31 && in.hour >= 20 && !night && g.l.year != in.now.y && g.party == 0) {
    g.l.year = uint16_t(in.now.y);
    feast(g);
  }
  if (g.party > 0) {
    g.party = std::max(0.f, g.party - dt);
    if (g.feast && g.party == 0) feast_over(g);
    else if (g.feast && std::fmod(g.party, 5.f) < dt) {
      const Turn turn = party_turn(g);
      say(g, turn == Turn::Song ? Sound::Sing : turn == Turn::Ball ? Sound::Yip : Sound::Dance);
    }
    if (!after(g)) { g.front = true; return; }
  }
  if (g.emote_t > 0 && g.emote == Emote::Shades && g.eat == 0 && idle(g) && !after(g)) { g.front = true; g.goal = g.x; return; }  // cool takes its time
  if (boxing(g, in, night, dt)) return;
  if (g.eat == 0 && g.refuse == 0 && !shows(g, dt, night)) act(g, in, dt);
  g.x = std::clamp(g.x, lo(g.inside), hi(g.inside));
}

// Close to him when you touch him or his hands are busy; the whole view when he roams or is left alone.
static void camera(Game &g, bool touch, float dt) {
  if (g.trip > 0 || journey::active(g) || g.scene != Scene::None) { g.near = g.zoom = 0; return; }
  g.near = touch ? NEAR : std::max(0.f, g.near - dt);
  const bool small = g.hobby == Hobby::Paint || g.hobby == Hobby::Garden || g.hobby == Hobby::Guitar;
  const bool wide = g.errand != Go::None || g.door > 0 || (after(g) && !g.asleep) || fishing(g) || g.lost > 0 || g.haul_t > 0 || g.party > 0 || g.boards > 0 ||
                    g.hug > 0 || g.aside != Aside::None || g.slide != 0 || (g.tools > 0 && g.going) || (g.hobby_t > 0 && !small);
  const bool close = g.near > 0 || g.doing > 0 || g.eat > 0 || g.hobby_t > 0 || g.pet_t > 0 || g.toy_t > 0;
  g.zoom = std::clamp(g.zoom + (close && !wide ? dt : -dt) / ZOOM_TIME, 0.f, 1.f);
}

static void clock_step(Game &g) {
  Clock &c = g.clock;
  switch (g.field) {
    case 0: c.h = (c.h + 1) % 24; break;
    case 1: c.mi = (c.mi + 1) % 60; break;
    case 2: c.d = c.d % days_in(c.y, c.mo) + 1; break;
    case 3: c.mo = c.mo % 12 + 1; break;
    case 4: c.y = c.y >= 2099 ? 2026 : c.y + 1; break;
  }
  c.d = std::min(c.d, days_in(c.y, c.mo));
}

static void clock_update(Game &g, const Input &in, float dt, bool a, bool b, bool c) {
  if (c) { g.screen = Screen::Island; g.hold = 0; return; }  // as it was
  if (b) { clock_step(g); g.hold = 0; }
  else if (in.b && (g.hold += dt) > .6f) { clock_step(g); g.hold = .5f; }  // held: ten a second
  if (a && ++g.field > 4) {
    g.screen = Screen::Island;
    g.clock_set = g.touched = true;
    say(g, Sound::Happy);
    g.hold = 0;
  }
}

static void setup_update(Game &g, const Input &in, float dt, bool press) {  // field: 1 once it worked
  if ((in.link == Link::Ok) != g.field) { g.field = in.link == Link::Ok; g.hold = 0; }
  if (in.link == Link::Busy) press = false;  // it would throw the new network away
  if (press || (g.hold += dt) > (g.field ? 10 : 600)) { g.screen = Screen::Island; g.hold = 0; }
}

// Hold B: set the clock. Hold A: Wi-Fi and the rest.
static bool held(Game &g, const Input &in, float dt) {
  if (!(in.a || in.b) || (g.hold += dt) < 3) return false;
  g.hold_b = -1;
  g.screen = in.b ? Screen::Clock : Screen::Setup;
  g.clock = in.now;
  g.field = 0;
  g.tools = 0;
  g.hold = in.b ? -1e9f : 0;  // this press does not count up
  return true;
}
static void mail_update(Game &g, const Input &in, bool press) {
  if (!in.mail) g.screen = Screen::Island;
  else if (press && ++g.page >= pages(in.mail)) { g.screen = Screen::Island; g.mail_read = true; tree::feed(g, tree::Feed::Letter); }
}

// B acts when you let go: held a little longer it takes a picture. True: it was a short press.
static bool aimed(Game &g, const Input &in, bool b, float dt) {
  if (g.screen != Screen::Island || in.a || in.pair >= 0) { g.hold_b = -1; return false; }
  if (b) g.hold_b = 0;
  if (g.hold_b < 0) return false;
  if (in.b) { g.hold_b += dt; return false; }
  const bool brief = g.hold_b < AIM;
  if (!brief) { g.shot = Snap::You; say(g, Sound::Snap); }
  g.hold_b = -1;
  return brief;
}
// Claude waits for you. A: yes, once. B: no. C: later.
static bool pending(const Game &g, const Input &in) { return in.ask && *in.ask->id && strcmp(in.ask->id, g.answered); }
static void ask_update(Game &g, const Input &in, float dt, bool a, bool b, bool c) {
  if (g.sent_t > 0) {
    if ((g.sent_t -= dt) <= 0) g.screen = g.from;
    return;
  }
  if (!pending(g, in)) { g.screen = g.from; return; }
  if (strcmp(g.asking, in.ask->id)) {  // another one: a press was not meant for it
    std::snprintf(g.asking, sizeof g.asking, "%s", in.ask->id);
    g.ask_t = 0;
  }
  if ((g.ask_t += dt) < .5f) return;
  if (c || g.ask_t > 30) g.screen = g.from;
  else if (a != b) {
    g.decision = a ? 1 : -1;
    std::snprintf(g.answered, sizeof g.answered, "%s", g.asking);
    g.sent_t = 1.2f;
    if (a && g.ask_t < 5) g.smitten = 3;
    say(g, a ? Sound::Happy : Sound::No);
  }
}
static void listen(Game &g, bool on) {
  push_to_talk(g, on);
  g.listen = on ? 5 : 0;
}

static void album_update(Game &g, const Input &in, bool a, bool b, bool c) {
  if (c || in.photos <= 0) { g.screen = Screen::Island; return; }
  g.page = (g.page + (a ? 1 : 0) + (b ? in.photos - 1 : 0)) % in.photos;
}
Mood buddy_mood(const Game &g, const Input &in) {
  if (in.claude == Claude::Off) return Mood::Sleep;
  if (in.claude == Claude::Waiting || pending(g, in)) return Mood::Attention;
  if (g.dizzy > 0) return Mood::Dizzy;
  if (g.smitten > 0) return Mood::Heart;
  if (g.hooray > 0) return Mood::Celebrate;
  return in.claude == Claude::Working || (in.said && in.said->running > 0) ? Mood::Busy : Mood::Idle;
}
static void buddy_update(Game &g, const Input &in, bool press) {
  if (press) { g.screen = Screen::Island; return; }
  if (in.shake) g.dizzy = 2;
}
void update(Game &g, const Input &in, float dt) {
  if (g.unnumbered && !g.id && g.screen != Screen::Eggs && g.screen != Screen::Hatch && !g.l.nobody) g.id = new_id(g);  // hatched before pets had a number
  g.today = today(g, in);
  g.t += dt;
  const bool a = in.a && !g.wasA, b = in.b && !g.wasB, c = in.c && !g.wasC;
  g.wasA = in.a;
  g.wasB = in.b;
  g.wasC = in.c;
  const bool let = aimed(g, in, b, dt);
  g.print_t = std::max(0.f, g.print_t - dt);
  for (float *v : {&g.dizzy, &g.smitten, &g.hooray}) *v = std::max(0.f, *v - dt);
  if (in.said && in.said->beat) {
    const long long m = in.said->tokens / 50000;
    if (g.milestone >= 0 && m > g.milestone) g.hooray = 3;
    g.milestone = m;
  }
  if (in.pair >= 0) { g.hold = 0; return; }  // the code covers the screen
  if (g.screen == Screen::Clock) return clock_update(g, in, dt, a, b, c);
  if (g.screen == Screen::Album) return album_update(g, in, a, b, c);
  if (g.screen == Screen::Setup) return setup_update(g, in, dt, a || b || c);
  if (g.screen == Screen::Ask) return ask_update(g, in, dt, a, b, c);
  if (a && pending(g, in) && (g.screen == Screen::Island || g.screen == Screen::Mail || g.screen == Screen::Buddy)) {  // before anything else
    g.from = g.screen == Screen::Buddy ? Screen::Buddy : Screen::Island;
    if (g.listen > 0) listen(g, false);
    std::snprintf(g.asking, sizeof g.asking, "%s", in.ask->id);
    g.screen = Screen::Ask;
    g.ask_t = g.sent_t = g.hold = 0;
    g.tap = -1;
    g.tools = 0;
    return;
  }
  if (g.screen == Screen::Buddy) return buddy_update(g, in, a || b || c);
  if (g.listen > 0 && (g.listen -= dt) <= 0) listen(g, false);
  if (g.tap >= 0) {
    if (in.b || g.screen != Screen::Island) g.tap = -1;
    else if (in.a) { if ((g.tap += dt) >= AIM) g.tap = -1; }
    else { g.tap = -1; listen(g, !g.talking); }
  }
  if (a || b) g.hold = 0;
  if (g.screen == Screen::Mail) {
    mail_update(g, in, a || b || c);
    if (!(in.a && in.b)) {
      if (!held(g, in, dt) && !in.a && !in.b) g.hold = 0;
      return;
    }
  }
  if (in.a && in.b) {
    if (g.screen != Screen::Eggs && g.screen != Screen::Hatch && g.scene == Scene::None) {
      g.hold += dt;
      if (g.hold >= 0.6f && g.hold < 3.f && g.screen == Screen::Island) push_to_talk(g, true);
      if (g.hold >= 3.f) {  // calls the ship, or sends it away
        push_to_talk(g, false);
        g.hold = -1e9f;  // once for each press
        if (g.screen == Screen::Mail) g.screen = Screen::Island;
        g.l.ship = !g.l.ship || stage(g) == Elder;
        g.touched = true;
        if (!g.asleep) say(g, g.l.ship ? Sound::Gift : Sound::No);
      }
    }
    return;
  }
  if (g.talking && g.listen <= 0) push_to_talk(g, false);
  switch (g.screen) {
    case Screen::Eggs:
      if (!g.laid) lay(g);
      if (b || c) g.egg = (g.egg + 1) % g.eggs;
      g.species = g.nest[g.egg] / COATS;
      g.l.coat = g.nest[g.egg] % COATS;
      if (a) { g.screen = Screen::Hatch; g.hatch = 0; say(g, Sound::Egg); }
      break;
    case Screen::Hatch:
      if ((g.hatch += dt) >= 3) { g.lonely = g.temper = 0; g.bond = 60; seed_traits(g); g.id = new_id(g); note(g, Moment::Hatched); g.screen = Screen::Island; say(g, Sound::Happy); g.touched = true; g.l.nobody = 0; tree::born(g); for (Kin &k : g.l.heir) k = NOBODY; }
      break;
    default:
      if (g.shoot > 0 && (g.shoot -= dt) <= 0) { g.shot = Snap::Him; say(g, Sound::Snap); }
      island_update(g, in, dt, a, let, c);
      if (g.trip <= 0 && g.scene == Scene::None) follow(g, dt);
      if (!g.asleep && !g.nap && g.trip <= 0 && g.scene == Scene::None) {
        if (in.clap) { g.front = true; g.dance = 2.5f; emote(g, Emote::Music, "clap!"); say(g, Sound::Happy); }
        else if (in.blow) { add(g.fun, -5); emote(g, Emote::Wow, "whoosh!"); say(g, Sound::Chat); if (together(g)) start_play(g, Play::Chase, true); else g.greet = 1.5f; }
        else if (in.beat_bpm > 0 && !in.face_down && g.dance <= 0.5f) {
          g.front = true;
          g.dance = 4.0f;
          g.headphones = true;
          emote(g, Emote::Music, "jamming!");
        }
      }
      camera(g, a || let || in.shake, dt);
      if (g.screen == Screen::Mail) break;
      if (held(g, in, dt) || in.a || in.b) return;
  }
  g.hold = 0;
}
