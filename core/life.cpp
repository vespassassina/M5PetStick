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

void begin_scene(Game &g, Scene s) {
  g.errand = Go::None;
  g.tools = g.boards = g.guest = 0;
  g.scene = s;
  g.scene_t = g.told = 0;
  g.sum = g.right = 0;
  if (s == Scene::School) ask(g);
}
void end_scene(Game &g) {
  g.boards = 0;
  if (g.scene == Scene::None) return;
  put(g, false, g.scene == Scene::School ? SCHOOL : SHIP);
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
  g.party = 4;
  note(g, Moment::Grew);
  g.touched = true;
  say(g, Sound::Gift);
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
