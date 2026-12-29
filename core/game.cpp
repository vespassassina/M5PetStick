#include "game.h"
#include <algorithm>
#include <cmath>

static constexpr float LEFT = 60, RIGHT = WORLD - 60;
static constexpr float HUNGER_PER_S = 100.f / (8 * 3600);  // full to starving in 8 h

static float rnd(Game &g) {  // 0..1
  g.rng = g.rng * 1103515245u + 12345u;
  return (g.rng >> 16 & 0x7fff) / 32767.f;
}

int apple_count(const Game &g) {
  int n = 0;
  for (auto &a : g.apples) n += a.on;
  return n;
}

static void drop(Game &g, float x, float height) {
  for (auto &a : g.apples)
    if (!a.on) { a = {std::clamp(x, LEFT, RIGHT), height, true}; return; }
}

void elapse(Game &g, float seconds) {
  if (seconds > 0) g.hunger = std::min(100.f, g.hunger + seconds * HUNGER_PER_S);
}

static void island_update(Game &g, const Input &in, float dt, bool a, bool b) {
  elapse(g, dt);
  g.asleep = in.hour >= 21 || in.hour < 7;
  g.eat = std::max(0.f, g.eat - dt);
  g.heart = std::max(0.f, g.heart - dt);
  if (a) drop(g, g.x + g.dir * 45, 20);
  if (b) g.heart = 1.5f;
  if (in.shake && apple_count(g) < 2) {
    drop(g, g.x - 30, 55);
    drop(g, g.x + 35, 45);
  }
  const float ground = 108;
  for (auto &ap : g.apples) {
    if (!ap.on) continue;
    if (ap.y < ground) ap.y = std::min(ground, ap.y + 90 * dt);
    else ap.x = std::clamp(ap.x + in.tilt * 30 * dt, LEFT, RIGHT);
  }
  g.moving = false;
  if (std::fabs(in.tilt) > .25f) {
    g.x += in.tilt * 40 * dt;
    g.goal = g.x;
    g.dir = in.tilt > 0 ? 1 : -1;
  } else if (!g.asleep && g.eat == 0) {
    Apple *food = nullptr;
    for (auto &ap : g.apples)
      if (ap.on && ap.y >= ground && (!food || std::fabs(ap.x - g.x) < std::fabs(food->x - g.x))) food = &ap;
    if (food) g.goal = food->x;
    float d = g.goal - g.x, step = (g.hunger > 75 ? 14 : 28) * dt;
    if (std::fabs(d) > step) {
      g.dir = d > 0 ? 1 : -1;
      g.x += g.dir * step;
      g.moving = true;
    } else if (food) {
      food->on = false;
      g.eat = 1.5f;
      g.hunger = std::max(0.f, g.hunger - 30);
    } else if ((g.wait += dt) > 3) {
      g.wait = 0;
      g.goal = std::clamp(g.x + (rnd(g) - .5f) * 200, LEFT, RIGHT);
    }
  }
  g.x = std::clamp(g.x, LEFT, RIGHT);
}

void update(Game &g, const Input &in, float dt) {
  g.t += dt;
  const bool a = in.a && !g.wasA, b = in.b && !g.wasB;
  g.wasA = in.a;
  g.wasB = in.b;
  if (in.a && in.b) {
    if (g.screen != Screen::Eggs && (g.hold += dt) >= 3) {
      g = Game{};
      g.wasA = g.wasB = true;
    }
    return;
  }
  g.hold = 0;
  switch (g.screen) {
    case Screen::Eggs:
      if (b) g.species = (g.species + 1) % 3;
      if (a) { g.screen = Screen::Hatch; g.hatch = 0; }
      break;
    case Screen::Hatch:
      if ((g.hatch += dt) >= 3) g.screen = Screen::Island;
      break;
    case Screen::Island:
      island_update(g, in, dt, a, b);
      break;
  }
}
