#include "game.h"
#include <algorithm>
#include <cmath>

static constexpr float LEFT = 60, RIGHT = WORLD - 60, GROUND = 108;
static constexpr float HUT = 286, TREES[2] = {130, 455};
static constexpr float HOUR = 3600, AWAY_MAX = 48 * HOUR;
static constexpr float WANTS = 60;  // above this it shows and acts

static float rnd(Game &g) {  // 0..1
  g.rng = g.rng * 1103515245u + 12345u;
  return (g.rng >> 16 & 0x7fff) / 32767.f;
}
static void add(float &want, float v) { want = std::clamp(want + v, 0.f, 100.f); }

bool pet_night(int hour) { return hour >= 21 || hour < 7; }

int apple_count(const Game &g) {
  int n = 0;
  for (auto &a : g.apples) n += a.on;
  return n;
}

Want want(const Game &g) {
  const float v[] = {WANTS, g.hunger, g.energy, g.fun, g.love};
  return Want(std::max_element(v, v + 5) - v);
}

bool yawning(const Game &g, const Input &in) {
  return in.battery < 15 && !g.asleep && std::fmod(g.t, 7.f) < 1.2f;
}

static void drop(Game &g, float x, float height) {
  for (auto &a : g.apples)
    if (!a.on) { a = {std::clamp(x, LEFT, RIGHT), height, true}; g.touched = true; return; }
}

static void live(Game &g, float s, bool night) {  // wants grow, sleep mends
  const bool sleeps = night || g.nap;
  add(g.hunger, s * 100 / ((sleeps ? 16 : 8) * HOUR));
  add(g.energy, night ? -s * 100 / (8 * HOUR) : g.nap ? -s * 100 / HOUR : s * 100 / (16 * HOUR));
  if (!sleeps) {
    add(g.fun, s * 100 / (6 * HOUR));
    add(g.love, s * 100 / (5 * HOUR));
  }
  if (g.nap && g.energy < 20) g.nap = false;
}

void elapse(Game &g, float seconds, int hour) {
  if (!(seconds > 0)) return;
  for (float left = std::min(seconds, AWAY_MAX); left > 0; left -= 600) {
    live(g, std::min(left, 600.f), pet_night(((hour - int(std::ceil(left / HOUR))) % 24 + 24) % 24));
    if (want(g) == Want::Rest) { g.nap = true; g.x = g.goal = HUT; }
  }
}

void welcome(Game &g, float away, int hour) {
  if (g.screen != Screen::Island || away < 600) return;
  const bool sleeps = pet_night(hour) || g.nap;
  if (away >= AWAY_MAX) { g.sulk = 10; g.grass = 1; }  // asleep, it sulks when it wakes
  else if (!sleeps) { g.greet = 2.5f; g.sound = Sound::Happy; }
  if (sleeps) g.smile = 2;
}

static bool walk(Game &g, float to, float speed, float dt) {  // true when there
  const float d = to - g.x, step = speed * dt;
  if (std::fabs(d) <= step) { g.x = to; return true; }
  g.dir = d > 0 ? 1 : -1;
  g.x += g.dir * step;
  g.moving = true;
  return false;
}
static void wander(Game &g, float centre, float range, float speed, float pause, float dt) {
  if (std::fabs(g.goal - centre) > range) g.goal = centre;
  if (!walk(g, g.goal, speed, dt) || (g.wait += dt) < pause) return;
  g.wait = 0;
  g.goal = std::clamp(centre + (rnd(g) * 2 - 1) * range, LEFT, RIGHT);
}

static void use(Game &g) {
  switch (g.tool) {
    case Tool::Apple:
      if (g.hunger < 20 && !g.asleep) { g.refuse = 1.4f; g.sound = Sound::No; }
      else drop(g, g.x + g.dir * 45, 20);
      break;
    case Tool::Hand:
      if (g.asleep) { g.smile = 2; break; }
      g.heart = 1.5f;
      add(g.love, -25);
      g.sound = Sound::Happy;
      g.touched = true;
      break;
    case Tool::Ball:
      if (g.asleep && !g.nap) { g.smile = 2; break; }
      if (g.ball.on) break;
      if (g.x < LEFT + 130) g.dir = 1;
      if (g.x > RIGHT - 130) g.dir = -1;
      g.ball = {g.x + g.dir * 14, 90, g.dir * 130.f, -80, g.x, true, false};
      g.touched = true;
      break;
  }
}

static void things_move(Game &g, const Input &in, float dt) {
  for (auto &ap : g.apples) {
    if (!ap.on) continue;
    if (ap.y < GROUND) ap.y = std::min(GROUND, ap.y + 90 * dt);
    else ap.x = std::clamp(ap.x + in.tilt * 30 * dt, LEFT, RIGHT);
  }
  Ball &b = g.ball;
  if (!b.on || b.held) return;
  b.vy += 260 * dt;
  b.y += b.vy * dt;
  if (b.y > GROUND) { b.y = GROUND; b.vy *= -.5f; }
  b.vx -= b.vx * std::min(1.f, 1.1f * dt);
  b.x = std::clamp(b.x + b.vx * dt, LEFT, RIGHT);
}

static void act(Game &g, const Input &in, float dt) {
  Ball &b = g.ball;
  if (b.on) {
    if (!b.held) {
      if (walk(g, b.x, 75, dt)) b.held = true;
    } else if (walk(g, b.home, 60, dt)) {
      b.on = b.held = false;
      g.goal = g.x;
      g.heart = 1.2f;
      add(g.fun, -30);
      g.sound = Sound::Happy;
      g.touched = true;
    }
    return;
  }
  Apple *food = nullptr;
  if (g.hunger >= 20)
    for (auto &ap : g.apples)
      if (ap.on && ap.y >= GROUND && (!food || std::fabs(ap.x - g.x) < std::fabs(food->x - g.x))) food = &ap;
  if (food) {
    if (walk(g, food->x, g.hunger > 75 ? 18 : 28, dt)) {
      food->on = false;
      g.eat = 1.5f;
      add(g.hunger, -30);
      g.sound = Sound::Eat;
      g.touched = true;
    }
    return;
  }
  if (std::fabs(in.tilt) > .25f) {
    g.x += in.tilt * 40 * dt;
    g.goal = g.x;
    g.dir = in.tilt > 0 ? 1 : -1;
    return;
  }
  switch (want(g)) {
    case Want::Food: wander(g, TREES[g.x > (TREES[0] + TREES[1]) / 2], 28, 28, 3, dt); break;  // waits under the tree
    case Want::Rest: if (walk(g, HUT, 16, dt)) { g.nap = true; g.goal = g.x; } break;
    case Want::Play: wander(g, std::clamp(g.x, LEFT + 80, RIGHT - 80), 80, 55, .3f, dt); break;
    case Want::Love: g.front = true; g.goal = g.x; break;                                        // stands and looks at you
    case Want::None: wander(g, g.x, 100, 28, 3, dt); break;
  }
}

static void island_update(Game &g, const Input &in, float dt, bool a, bool b) {
  const bool night = pet_night(in.hour);
  live(g, dt, night);
  bool busy = g.ball.on;
  for (auto &ap : g.apples) busy |= ap.on && g.hunger >= 20;
  g.asleep = night || (g.nap && !busy);
  for (float *v : {&g.eat, &g.heart, &g.refuse, &g.smile, &g.greet, &g.tools}) *v = std::max(0.f, *v - dt);
  g.moving = g.front = false;

  if (a || b) {
    if (g.tools == 0) ;  // the first press only shows them
    else if (b) g.tool = Tool((int(g.tool) + 1) % 3);
    else use(g);
    g.tools = 3;
  }
  if (in.shake && apple_count(g) < 2) {
    drop(g, g.x - 30, 55);
    drop(g, g.x + 35, 45);
  }
  things_move(g, in, dt);
  if (g.asleep) {
    g.x = std::clamp(g.x, LEFT, RIGHT);
    g.goal = g.x;
    return;
  }
  if (g.sulk > 0) {
    if ((g.sulk = std::max(0.f, g.sulk - dt)) == 0) { g.hug = 3; g.sound = Sound::Happy; }
    return;
  }
  if (g.hug > 0) { g.hug = std::max(0.f, g.hug - dt); g.front = true; return; }
  g.grass = std::max(0.f, g.grass - dt / 60);
  if (g.greet > 0) { g.front = true; return; }
  if (g.eat == 0 && g.refuse == 0) act(g, in, dt);
  g.x = std::clamp(g.x, LEFT, RIGHT);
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

static void clock_update(Game &g, const Input &in, float dt, bool a, bool b) {
  if (b) { clock_step(g); g.hold = 0; }
  else if (in.b && (g.hold += dt) > .6f) { clock_step(g); g.hold = .5f; }  // held: ten a second
  if (a && ++g.field > 4) {
    g.screen = Screen::Island;
    g.clock_set = g.touched = true;
    g.sound = Sound::Happy;
    g.hold = 0;
  }
}

static void setup_update(Game &g, const Input &in, float dt, bool press) {  // field: 1 once it worked
  if ((in.link == Link::Ok) != g.field) { g.field = in.link == Link::Ok; g.hold = 0; }
  if (in.link == Link::Busy) press = false;  // it would throw the new network away
  if (press || (g.hold += dt) > (g.field ? 10 : 600)) { g.screen = Screen::Island; g.hold = 0; }
}

void update(Game &g, const Input &in, float dt) {
  g.t += dt;
  const bool a = in.a && !g.wasA, b = in.b && !g.wasB;
  g.wasA = in.a;
  g.wasB = in.b;
  if (g.screen == Screen::Clock) return clock_update(g, in, dt, a, b);
  if (g.screen == Screen::Setup) return setup_update(g, in, dt, a || b);
  if (a || b) g.hold = 0;
  if (in.a && in.b) {
    if (g.screen != Screen::Eggs && (g.hold += dt) >= 3) {
      const uint32_t rng = g.rng;
      g = Game{};
      g.rng = rng;
      g.wasA = g.wasB = g.touched = true;
    }
    return;
  }
  switch (g.screen) {
    case Screen::Eggs:
      if (b) g.species = (g.species + 1) % 3;
      if (a) { g.screen = Screen::Hatch; g.hatch = 0; g.sound = Sound::Egg; }
      break;
    case Screen::Hatch:
      if ((g.hatch += dt) >= 3) { g.screen = Screen::Island; g.sound = Sound::Happy; g.touched = true; }
      break;
    default:
      island_update(g, in, dt, a, b);
      if ((in.a || in.b) && (g.hold += dt) >= 3) {  // hold B: set the clock. Hold A: Wi-Fi and the rest
        g.screen = in.b ? Screen::Clock : Screen::Setup;
        g.clock = in.now;
        g.field = 0;
        g.tools = 0;
        g.hold = in.b ? -1e9f : 0;  // this press does not count up
        return;
      }
      if (in.a || in.b) return;
  }
  g.hold = 0;
}
