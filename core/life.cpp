#include "inner.h"
#include <algorithm>
using namespace inner;
static constexpr float DAY = 86400;
static constexpr int SUMS = 3;

int stage(const Game &g) {
  const double days = g.life / DAY;
  return (days >= 1) + (days >= 3) + (days >= 7) + (days >= 12) + (days >= 30);
}
Kin kin(const Game &g) { return Kin(g.species * COATS + g.l.coat); }
uint16_t today(const Input &in) { return uint16_t(std::max(0, in.now.y - 2000) * 372 + in.now.mo * 31 + in.now.d); }

bool can(const Game &g, const Input &in, Go what) {
  const int s = stage(g);
  switch (what) {
    case Go::Door: case Go::Boat: case Go::Dance: case Go::Fish: return true;
    case Go::School: return (s == Pupil || s == Teen) && g.l.lesson != today(in);
    case Go::Party: return true;
    case Go::Garden: case Go::Kite: return s >= Toddler;
    case Go::Paint: case Go::Guitar: return s >= Pupil;
    case Go::Stars: return s >= Teen && dark(in);
    case Go::Fly: return s >= Grown;
    case Go::Trip: return s >= Teen;
    case Go::Space: return g.l.ship;
    default: return false;
  }
}
int row(const Game &g, const Input &in, Go *out) {
  int n = 0;
  for (int i = 1; i < int(Go::Count); i++) if (can(g, in, Go(i))) out[n++] = Go(i);
  return n;
}

// School: three sums with apples.
int answer(const Game &g) { return g.minus ? g.some - g.more : g.some + g.more; }
static void ask(Game &g) {
  const bool teen = stage(g) >= Teen;
  g.minus = teen && rnd(g) < .5f;
  const int most = teen ? 9 : 6;
  if (g.minus) {
    g.some = 3 + int(rnd(g) * 6.99f);
    g.more = 1 + int(rnd(g) * (g.some - 1.01f));
  } else {
    g.some = 1 + int(rnd(g) * (most - 1.01f));
    g.more = 1 + int(rnd(g) * (most - g.some - .01f));
  }
  const int is = answer(g), off = 1 + int(rnd(g) * 1.99f);
  const int wrong = is - off >= 1 && rnd(g) < .5f ? is - off : is + off;
  const bool up = rnd(g) < .5f;
  g.top = up ? is : wrong;
  g.bottom = up ? wrong : is;
  g.scene_t = 0;
}
static void school(Game &g, const Input &in, float dt, bool b, bool c) {
  if (g.told > 0) {
    if ((g.told = std::max(0.f, g.told - dt)) > 0) return;
    if (++g.sum < SUMS) return ask(g);
    g.l.stars = uint8_t(std::min(250, g.l.stars + g.right));
    g.l.lesson = today(in);
    add(g.fun, -15);
    g.touched = true;
    end_scene(g);
    if (friends(g) == 0 || rnd(g) < .5f) meet(g);
    g.heart = 1.5f;
    return say(g, Sound::Happy);
  }
  g.scene_t += dt;
  const bool own = g.scene_t >= 8;  // you say nothing, so he does
  if (!b && !c && !own) return;
  g.good = own ? rnd(g) < .7f : (b ? g.top : g.bottom) == answer(g);
  g.right += g.good;
  g.told = 2;
  say(g, g.good ? Sound::Gift : Sound::Chat);
}

static void space(Game &g, float dt, bool b, bool c) {
  const float was = g.scene_t;
  g.scene_t += dt;
  if (was < 3 && (b || c)) return end_scene(g);
  if (was < 3 && g.scene_t >= 3) say(g, Sound::Launch);
  if (g.scene_t >= 9) leave(g);
}

// Flying: up, through the stars, and down again. Nothing can go wrong.
float star_time(int i) { return 3.5f + i * 1.3f; }
float star_height(int i) { return .5f + .32f * std::sin(i * 1.9f) + .1f * std::sin(i * 4.3f); }
static void fly(Game &g, const Input &in, float dt, bool b) {
  g.scene_t += dt;
  if (b) g.scene_t = std::max(g.scene_t, FLIGHT);
  if (g.scene_t >= FLIGHT) {
    g.height = std::max(0.f, g.height - dt / LANDING);
    g.climb = -.3f;
    if (g.scene_t < FLIGHT + LANDING + .5f) return;
    uint8_t &n = g.l.hobby[int(Hobby::Fly)];
    n += n < 250;
    add(g.fun, -25);
    g.touched = true;
    end_scene(g);
    g.heart = 1.5f;
    return say(g, Sound::Happy);
  }
  const float want = g.scene_t < 2 ? .25f : std::fabs(in.tilt) > .08f ? std::clamp(-in.tilt * 1.2f, -.6f, .6f) : 0;  // level: it flies itself
  g.climb += (want - g.climb) * std::min(1.f, 4 * dt);
  g.height = std::clamp(g.height + g.climb * dt, g.scene_t < 2 ? 0.f : .08f, 1.f);
  for (int i = 0; i < FLY_STARS; i++)
    if (!(g.got >> i & 1) && std::fabs(star_time(i) - g.scene_t) < .15f && std::fabs(star_height(i) - g.height) < .14f) {
      g.got |= 1u << i;
      g.right++;
      say(g, Sound::Egg);
    }
}

// Trips by plane
bool flies(const Game &g) { return g.way[0] > NOWHERE; }
bool in_town(const Game &g) { return g.trip > 0 && !g.early && g.place > NOWHERE && g.trip < g.span * .7f && g.trip > g.span * .3f; }

// Friends
bool dark(const Input &in) { return in.hour * 60 < in.rise - 30 || in.hour * 60 > in.set + 30 || in.hour >= 19; }
int friends(const Game &g) {
  int n = 0;
  for (Kin k : g.l.friends) n += k != NOBODY;
  return n;
}
int closeness(const Game &g, Kin k) {
  for (int i = 0; i < FRIENDS; i++) if (g.l.friends[i] == k && k != NOBODY) return g.l.close[i];
  return 0;
}
Kin meet(Game &g) {
  for (int i = 0; i < FRIENDS; i++) {
    if (g.l.friends[i] != NOBODY) continue;
    Kin k = Kin(rnd(g) * (SPECIES - .01f)) * COATS + (rnd(g) < 1 / 12.f ? GOLDEN : int(rnd(g) * 2.99f));
    auto taken = [&] {
      if (k / COATS == g.species) return true;
      for (Kin f : g.l.friends) if (f != NOBODY && f / COATS == k / COATS) return true;
      return false;
    };
    while (taken()) k = Kin((k + COATS) % (SPECIES * COATS));
    g.l.friends[i] = k;
    g.l.close[i] = 0;
    g.touched = true;
    return k;
  }
  return NOBODY;
}
void visit(Game &g, bool night, Kin who) {
  if (night || g.nap || g.asleep || g.door > 0 || g.casts > 0 || g.dance > 0 || g.sulk > 0 || g.guest > 0 || g.party > 0 || g.hobby_t > 0) return;
  if (who == NOBODY) g.invited = false;
  g.who = who;
  g.by_ship = false;
  g.guest = 60;
  g.guest_in = g.inside;
  g.guest_x = beside(g, g.x);
  g.goal = g.x;
  g.doing = 0;
  g.greet = 2;
  say(g, Sound::Hello);
}
void company(Game &g, const Input &in, float dt) {
  const bool night = pet_night(in.hour);
  if (g.guest > 0) {
    if (g.who == NOBODY) return;
    if (closeness(g, g.who) >= 3 && g.guest > 30 && g.guest - dt <= 30) {  // he brought something
      drop(g, g.guest_x - 14, 80);
      drop(g, g.guest_x + 14, 90);
      add(g.love, -20);
      g.heart = 1.5f;
      say(g, Sound::Gift);
    }
    if (g.guest < 48 && g.guest > 33 && g.guest_in == g.inside) {  // catch me
      const float mid = (g.inside ? ROOM : WORLD) / 2.f, way = std::sin(g.guest * .9f);
      g.guest_x = std::clamp(g.guest_x + (way > 0 ? 62 : -62) * dt, mid - (mid - 60), mid + (mid - 60));
    }
    return;
  }
  if (night || in.sky == Sky::Storm) return;
  if ((g.visitor -= dt) > 0) return;
  g.visitor = 0;
  if (g.errand != Go::None || want(g) != Want::None || g.ball.on || g.nap || g.party > 0) return;
  const bool space = g.l.pasts && !g.inside && rnd(g) < .25f;
  const int n = friends(g);
  Kin who;
  if (space) who = g.l.past[int(rnd(g) * (g.l.pasts - .01f))];
  else if (n == FRIENDS || (n && rnd(g) < .7f)) {
    int k = int(rnd(g) * (n - .01f));
    int i = 0;
    while (g.l.friends[i] == NOBODY || k-- > 0) i++;
    who = g.l.friends[i];
  } else who = meet(g);
  visit(g, night, who);
  if (g.guest <= 0) return;  // not now
  g.by_ship = space;
  g.visitor = 3600 + rnd(g) * 7200;
}

// Parties
void feast(Game &g) {
  g.party = FEAST;
  g.feast = true;  // what he was on his way to do waits
  g.doing = g.dance = g.hobby_t = 0;
  note(g, Moment::Grew);
  g.touched = true;
  say(g, Sound::Dance);
}
void feast_over(Game &g) {
  g.party = 0;
  g.feast = false;
  add(g.fun, -30);
  add(g.love, -20);
  g.heart = 1.5f;
  g.touched = true;
}

// Hobbies
bool outdoors(const Game &g, Go what) {
  switch (what) {
    case Go::Door: return g.inside;
    case Go::None: case Go::Dance: case Go::Paint: case Go::Guitar: return false;
    case Go::Party: return !g.inside;
    default: return true;
  }
}
int knack(const Game &g, Hobby h) { return skill(g.l.hobby[int(h)] * 2); }
void play(Game &g, Hobby h) {
  g.errand = Go::None;
  g.hobby = h;
  g.hobby_t = HOBBY_TIME;
  g.doing = 0;
  g.goal = g.x;
  g.dir = 1;
  if (h == Hobby::Guitar) say(g, Sound::Guitar);
}
void playing(Game &g, float dt) {
  g.dir = 1;
  g.goal = g.x;
  if (g.hobby == Hobby::Guitar && g.sound == Sound::None && std::fmod(g.hobby_t, 4.f) < dt && g.hobby_t > 3) say(g, Sound::Guitar);
  if ((g.hobby_t -= dt) > 0) return;
  g.hobby_t = 0;
  uint8_t &n = g.l.hobby[int(g.hobby)];
  n += n < 250;
  if (g.hobby == Hobby::Paint) g.l.paints = uint8_t(std::min(4, g.l.paints + 1));
  add(g.fun, -20);
  g.heart = 1.2f;
  g.touched = true;
  say(g, Sound::Happy);
}
bool pastime(Game &g, const Input &in) {
  static constexpr Go ALL[] = {Go::Paint, Go::Garden, Go::Kite, Go::Guitar, Go::Stars};
  Go may[5];
  int n = 0;
  for (Go w : ALL) if (can(g, in, w) && !(in.sky == Sky::Storm && outdoors(g, w))) may[n++] = w;
  if (!n || rnd(g) > .12f) return false;
  const Go w = may[int(rnd(g) * (n - .01f))];
  if (w == Go::Guitar) play(g, Hobby::Guitar);
  else g.errand = w;
  return true;
}
void run_errand(Game &g, float dt) {
  switch (g.errand) {
    case Go::School: if (reach(g, false, SCHOOL, 45, dt)) begin_scene(g, Scene::School); break;
    case Go::Space: if (reach(g, false, SHIP, 45, dt)) { g.errand = Go::None; g.boards = 60; } break;
    case Go::Paint: if (reach(g, true, EASEL, 45, dt)) play(g, Hobby::Paint); break;
    case Go::Garden: if (reach(g, false, GARDEN, 45, dt)) play(g, Hobby::Garden); break;
    case Go::Kite: if (reach(g, false, MEADOW, 45, dt)) play(g, Hobby::Kite); break;
    case Go::Stars: if (reach(g, false, SCOPE, 45, dt)) play(g, Hobby::Stars); break;
    case Go::Fly: if (reach(g, false, PLANE, 45, dt)) begin_scene(g, Scene::Fly); break;
    default: g.errand = Go::None;
  }
}

void begin_scene(Game &g, Scene s) {
  g.errand = Go::None;
  g.height = g.climb = 0;
  g.got = 0;
  g.tools = g.boards = g.guest = g.hobby_t = 0;
  g.scene = s;
  g.scene_t = g.told = 0;
  g.sum = g.right = 0;
  if (s == Scene::School) ask(g);
}
void end_scene(Game &g) {
  g.boards = 0;
  if (g.scene == Scene::None) return;
  put(g, false, g.scene == Scene::School ? SCHOOL : g.scene == Scene::Fly ? PLANE : SHIP);
  g.scene = Scene::None;
  g.fade = DOOR_TIME / 2;
}

bool scene_update(Game &g, const Input &in, float dt, bool a, bool b, bool c) {
  if (g.scene == Scene::None && g.boards == 0) return false;
  for (float *v : {&g.heart, &g.smile, &g.talk, &g.fade, &g.greet, &g.cheer}) *v = std::max(0.f, *v - dt);
  if (pet_night(in.hour)) { end_scene(g); return false; }  // bedtime
  if (g.boards > 0) {  // in the ship: it goes when you say so
    g.front = true;
    g.moving = false;
    g.boards = std::max(0.f, g.boards - dt);
    if (a) begin_scene(g, Scene::Space);
    else if (b || c) g.boards = 0;
    return true;
  }
  if (g.scene == Scene::School) school(g, in, dt, b, c);
  else if (g.scene == Scene::Fly) fly(g, in, dt, b);
  else space(g, dt, b, c);
  return true;
}

void celebrate(Game &g) {
  const int now = stage(g);
  if (!g.form && now >= Grown) {  // who did he become?
    g.form = g.trips + g.caught / 3 >= 7 ? 1 : 2;
    if (g.l.stars >= 10) g.l.caps = uint8_t(std::min(8, g.l.caps + 1));
  }
  if (now == Elder) g.l.ship = 1;
  g.l.stage = uint8_t(now);
  if (g.inside) g.seen = uint8_t(home_level(g));  // one party for both
  feast(g);
}

void lay(Game &g) {
  g.eggs = 0;
  for (Kin k : g.l.heir) if (k != NOBODY) g.nest[g.eggs++] = k;
  for (int s = 0; s < SPECIES; s++) g.nest[g.eggs++] = Kin(s * COATS + (rnd(g) < 1 / 12.f ? GOLDEN : int(rnd(g) * 2.99f)));
  g.egg = 0;
  g.laid = true;
}

void leave(Game &g) {
  Game n;
  n.rng = g.rng;
  n.t = g.t;
  n.wasA = g.wasA;
  n.wasB = g.wasB;
  n.wasC = g.wasC;
  n.kept = g.kept;
  n.seen = g.seen;
  n.trophies = g.trophies;
  n.finds = g.finds;
  n.heard = g.heard;
  n.claude = g.claude;
  n.l.house = uint8_t(home_level(g));
  n.l.caps = g.l.caps;
  n.l.cities = g.l.cities;
  n.l.paints = g.l.paints;
  n.l.year = g.l.year;
  std::copy(g.l.past, g.l.past + PAST, n.l.past);
  n.l.pasts = g.l.pasts;
  if (n.l.pasts == PAST) {  // the oldest star makes room
    std::copy(n.l.past + 1, n.l.past + PAST, n.l.past);
    n.l.pasts--;
  }
  n.l.past[n.l.pasts++] = kin(g);
  std::copy(g.l.kid, g.l.kid + KIDS, n.l.heir);
  n.l.nobody = 1;
  n.touched = true;
  g = n;
}
