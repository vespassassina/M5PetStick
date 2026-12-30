#include "street.h"
#include "emote.h"
#include "inner.h"
#include "shop.h"
#include <algorithm>
#include <cmath>

namespace street {
namespace {

const char *const NAMES[SPECIES] = {"Pip", "Ember", "Bubble", "Clover", "Plum", "Pebble", "Buzz", "Mochi"};

uint32_t mix(uint32_t x) {
  x ^= x >> 16;
  x *= 0x7feb352du;
  x ^= x >> 15;
  x *= 0x846ca68bu;
  x ^= x >> 16;
  return x;
}

}  // namespace

Mate classmate(const Game &g, int i) {
  const int idx = std::clamp(i, 0, MATES - 1);
  const uint32_t base = g.id ? g.id : uint32_t(g.species * 97 + g.l.coat * 13 + 7);
  int used[MATES] = {-1, -1, -1};
  Mate out{0, 0, NAMES[0]};
  for (int k = 0; k <= idx; k++) {
    uint32_t h = mix(base ^ uint32_t(k * 2654435761u + 19));
    int sp = int(h % SPECIES);
    while (sp == g.species || sp == used[0] || sp == used[1]) sp = (sp + 1) % SPECIES;
    used[k] = sp;
    const int coat = int((h >> 8) % COATS);
    out = {Kin(sp * COATS + coat), uint8_t((h >> 16) % 6), NAMES[sp]};
  }
  return out;
}

Folk folk_now(const Input &in) {
  if (in.sky == Sky::Storm || pet_night(in.hour)) return Nobody;
  if (in.hour >= 7 && in.hour <= 11) return Baker;
  if (in.hour >= 18 && in.hour <= 21) return Musician;
  return Fisher;
}

bool open_now(const Input &in, Spot s) {
  if (in.sky == Sky::Storm || pet_night(in.hour)) return false;
  if (s == AtBakery) return in.hour >= 7 && in.hour <= 15;  // bread in the morning & early afternoon
  return true;
}

Spot spot_at(float x) {
  if (std::fabs(x - CAFE) < 34) return AtCafe;
  if (std::fabs(x - BAKERY) < 34) return AtBakery;
  if (std::fabs(x - FRUIT) < 34) return AtFruit;
  if (std::fabs(x - SQUARE) < 42) return AtSquare;
  if (std::fabs(x - DOOR_SHOP) < 32) return AtShop;
  return Nowhere;
}

void enter(Game &g) {
  g.errand = Go::None;
  g.scene = Scene::Village;
  g.scene_t = 0;
  g.village_x = 42.f;
  g.village_goal = CAFE;
  g.village_step = 0;  // 0: head to cafe, 1: head to square, 2: head home
  g.village_pause = 0;
  g.tools = 0;
  g.fade = DOOR_TIME / 2;
  goodbye(g);
}

bool interact(Game &g, const Input &in) {
  const Spot s = spot_at(g.village_x);
  if (s == Nowhere || !open_now(in, s)) return false;
  switch (s) {
    case AtCafe:
      if (g.shop.shells < 2) { g.refuse = .9f; inner::say(g, Sound::No); return false; }
      g.shop.shells -= 2;
      g.buzz_t = 90.f;  // quick steps after coffee/cocoa!
      inner::add(g.energy, -18);
      inner::add(g.hunger, -10);
      g.heart = 1.6f;
      emote(g, Emote::Star, stage(g) >= Teen ? "coffee!" : "cocoa!");
      inner::say(g, Sound::Happy);
      g.touched = true;
      return true;
    case AtBakery:
      if (g.shop.shells < 1) { g.refuse = .9f; inner::say(g, Sound::No); return false; }
      g.shop.shells -= 1;
      inner::add(g.hunger, -25);
      g.eat = 1.5f;
      emote(g, Emote::Love, "warm bun!");
      inner::say(g, Sound::Eat);
      g.touched = true;
      return true;
    case AtFruit:
      if (g.shop.shells < 2) { g.refuse = .9f; inner::say(g, Sound::No); return false; }
      g.shop.shells -= 2;
      inner::add(g.hunger, -30);
      inner::add(g.fun, -10);
      g.eat = 1.5f;
      emote(g, Emote::Wow, "fresh fruit!");
      inner::say(g, Sound::Eat);
      g.touched = true;
      return true;
    case AtSquare:
      inner::add(g.love, -20);
      inner::add(g.fun, -15);
      g.heart = 1.5f;
      emote(g, Emote::Laugh, folk_now(in) == Musician ? "nice tune!" : "hi friends!");
      inner::say(g, Sound::Hello);
      g.touched = true;
      return true;
    case AtShop:
      begin_scene(g, Scene::Shop);
      return true;
    default:
      return false;
  }
}

bool update(Game &g, const Input &in, float dt, bool a, bool b, bool c) {
  (void)b;
  g.scene_t += dt;
  if (c || in.sky == Sky::Storm || pet_night(in.hour)) {
    end_scene(g);
    return false;
  }
  if (a) {
    interact(g, in);
    g.village_pause = 2.f;
  }
  const float speed = (g.buzz_t > 0 ? 64.f : 46.f);
  if (std::fabs(in.tilt) > .12f) {
    g.village_x = std::clamp(g.village_x + in.tilt * speed * 1.4f * dt, VILLAGE_EXIT, STREET_W - 24.f);
    g.dir = in.tilt > 0 ? 1 : -1;
    g.moving = true;
    g.village_goal = g.village_x;
    return true;
  }
  if (g.village_pause > 0) {
    g.village_pause = std::max(0.f, g.village_pause - dt);
    g.moving = false;
    return true;
  }
  // Autonomous stroll (GA2): Cafe (buy coffee if >= 2 shells) -> Square -> home
  const float d = g.village_goal - g.village_x;
  if (std::fabs(d) > speed * dt) {
    g.village_x += (d > 0 ? 1 : -1) * speed * dt;
    g.dir = d > 0 ? 1 : -1;
    g.moving = true;
    return true;
  }
  g.village_x = g.village_goal;
  g.moving = false;
  if (g.village_step == 0) {
    if (g.shop.shells >= 2) interact(g, in);  // buys a coffee/cocoa automatically!
    g.village_step = 1;
    g.village_goal = SQUARE;
    g.village_pause = 3.f;
  } else if (g.village_step == 1) {
    interact(g, in);  // waves at classmates/folk in the square
    g.village_step = 2;
    g.village_goal = VILLAGE_EXIT;
    g.village_pause = 3.f;
  } else {
    end_scene(g);
    return false;
  }
  return true;
}

}  // namespace street
