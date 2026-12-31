#include "activity.h"
#include "game.h"
#include "life.h"
#include "shop.h"
#include <algorithm>

namespace activity {

static constexpr Info TABLE[COUNT] = {
    // Mundane / daily
    {"Groceries",   "did groceries",   Mundane,  -8,  4, 0},
    {"Bus ride",    "rode the bus",    Mundane,  -8,  2, 0},
    {"Library",     "read at library", Mundane, -10,  2, 0},
    {"Laundry",     "folded laundry",  Mundane,  -6,  3, 0},
    {"Post office", "mailed a letter", Mundane,  -7,  2, 0},
    {"Coffee",      "had a coffee",    Mundane, -10, -6, 0},
    // Common / out & about
    {"Sightseeing", "went sightsee",   Common,  -14,  5, 1},
    {"Museum",      "saw a museum",    Common,  -14,  4, 1},
    {"Cathedral",   "saw cathedral",   Common,  -12,  3, 1},
    {"Park walk",   "walked in park",  Common,  -12,  4, 0},
    {"Cinema",      "saw a movie",     Common,  -16,  2, 0},
    {"Market",      "at the market",   Common,  -12,  4, 1},
    // Fun / social
    {"Pool party",  "pool party!",     Fun,     -22,  7, 1},
    {"Snowboard",   "snowboarding!",   Fun,     -22,  8, 2},
    {"Target range","at target range", Fun,     -18,  5, 2},
    {"Casino",      "at the casino",   Fun,     -18,  4, 3},
    {"Bowling",     "went bowling",    Fun,     -18,  6, 1},
    {"Karaoke",     "sang karaoke!",   Fun,     -20,  5, 1},
    // Uncommon / special
    {"Balloon",     "hot air balloon", Uncommon,-24,  4, 2},
    {"Aquarium",    "at aquarium",     Uncommon,-18,  3, 1},
    {"Glasshouse",  "botanical walk",  Uncommon,-16,  3, 1},
    {"Jazz club",   "live jazz!",      Uncommon,-20,  4, 1},
    {"Planetarium", "planetarium!",    Uncommon,-20,  2, 1},
    {"Flea market", "flea market!",    Uncommon,-16,  5, 2},
};

const Info &info(uint8_t kind) {
  return TABLE[kind % COUNT];
}

uint8_t pick(uint32_t &rng, int hour) {
  rng = rng * 1664525u + 1013904223u;
  const uint32_t r = (rng >> 16) % 100u;
  // Weighted tiers: 35% mundane, 30% common, 25% fun, 10% uncommon
  int base = r < 35 ? 0 : r < 65 ? 6 : r < 90 ? 12 : 18;
  // Evening leans slightly toward social/nightlife (cinema, casino, karaoke, jazz, planetarium)
  if (hour >= 19 && r >= 65) base = (r & 1) ? 12 : 18;
  rng = rng * 1664525u + 1013904223u;
  return uint8_t(base + int((rng >> 16) % 6u));
}

void enter(Game &g, uint8_t kind) {
  g.card = 0;
  g.scene = Scene::Activity;
  g.scene_t = 0;
  g.activity = State{};
  g.activity.kind = uint8_t(kind % COUNT);
  g.touched = true;
}

bool update(Game &g, const Input &in, float dt, bool a, bool b, bool c) {
  if (c) {
    end_scene(g);
    return false;
  }
  State &st = g.activity;
  st.t += dt;
  st.action_t = std::max(0.f, st.action_t - dt);

  if (b) {  // B switches to the next activity
    st.kind = uint8_t((st.kind + 1) % COUNT);
    st.t = 0.f;
    st.action_t = 0.f;
    st.hits = 0;
    g.sound = Sound::Chat;
  }
  if (a) {  // A interacts (shoot target, splash, spin slot, carve snow, bowl, sing)
    st.action_t = 0.6f;
    st.hits++;
    g.heart = 1.2f;
    g.sound = (st.kind == Casino || st.kind == TargetRange || st.kind == Bowling) ? Sound::Gift : Sound::Happy;
  }

  if (st.t >= 18.f) {
    const Info &inf = info(st.kind);
    g.fun = std::clamp(g.fun + float(inf.fun_delta), 0.f, 100.f);
    g.energy = std::clamp(g.energy + float(inf.energy_delta), 0.f, 100.f);
    if (inf.shells > 0) shop::earn(g, in, shop::Pay::Trip);
    g.cheer = 2.f;
    g.touched = true;
    end_scene(g);
    return false;
  }
  return true;
}

}  // namespace activity
