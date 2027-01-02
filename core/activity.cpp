#include "activity.h"
#include "game.h"
#include "life.h"
#include "shop.h"
#include <algorithm>

namespace activity {

static constexpr Info TABLE[COUNT] = {
    // Mundane / daily (0..17)
    {"Groceries",    "did groceries",   Mundane,  -8,  4, 0},
    {"Bus ride",     "rode the bus",    Mundane,  -8,  2, 0},
    {"Library",      "read at library", Mundane, -10,  2, 0},
    {"Laundry",      "folded laundry",  Mundane,  -6,  3, 0},
    {"Post office",  "mailed a letter", Mundane,  -7,  2, 0},
    {"Coffee",       "had a coffee",    Mundane, -10, -6, 0},
    {"Smile box",    "opened a box!",   Mundane, -14,  2, 1},
    {"Got mail",     "got real mail!",  Mundane, -10,  1, 0},
    {"Postcards",    "sent postcards",  Mundane, -12,  2, 0},
    {"PC work",      "worked on PC",    Mundane,  -9,  4, 1},
    {"Web builder",  "made a website!", Mundane, -15,  4, 2},
    {"PC art",       "made PC pics!",   Mundane, -14,  3, 1},
    {"Gardening",    "gardened today",  Mundane, -12,  4, 0},
    {"Lawn mower",   "cut the lawn",    Mundane,  -8,  6, 1},
    {"Woodchop",     "chopped a tree",  Mundane, -10,  8, 1},
    {"Birdwatch",    "watched birds",   Mundane, -12,  2, 0},
    {"Bottle note",  "bottle at sea!",  Mundane, -14,  2, 0},
    {"Flea market",  "flea market!",    Mundane, -14,  5, 2},
    // Common / out & about & crafts (18..35)
    {"Sightseeing",  "went sightsee",   Common,  -14,  5, 1},
    {"Museum",       "saw a museum",    Common,  -14,  4, 1},
    {"Cathedral",    "saw cathedral",   Common,  -12,  3, 1},
    {"Park walk",    "walked in park",  Common,  -12,  4, 0},
    {"Cinema",       "saw a movie",     Common,  -16,  2, 0},
    {"Market",       "at the market",   Common,  -12,  4, 1},
    {"Record shop",  "at record shop",  Common,  -16,  3, 1},
    {"Band T-shirt", "rocked band tee", Common,  -14,  1, 0},
    {"Painting",     "painted canvas",  Common,  -16,  3, 1},
    {"Sculpting",    "sculpted clay!",  Common,  -16,  4, 1},
    {"Campfire",     "made campfire",   Common,  -18,  3, 0},
    {"Camping",      "went camping!",   Common,  -20,  5, 1},
    {"Hiking",       "went hiking!",    Common,  -18,  8, 1},
    {"Sunbathing",   "sunbathed!",      Common,  -16, -4, 0},
    {"Snorkeling",   "went snorkeling", Common,  -20,  6, 1},
    {"Astronomy",    "stargazing!",     Common,  -18,  2, 1},
    {"Glasshouse",   "botanical walk",  Common,  -16,  3, 1},
    {"Aquarium",     "at aquarium",     Common,  -18,  3, 1},
    // Fun / social / tech & hobbies (36..53)
    {"Pool party",   "pool party!",     Fun,     -22,  7, 1},
    {"Snowboard",    "snowboarding!",   Fun,     -22,  8, 2},
    {"Target range", "at target range", Fun,     -18,  5, 2},
    {"Casino",       "at the casino",   Fun,     -18,  4, 3},
    {"Bowling",      "went bowling",    Fun,     -18,  6, 1},
    {"Karaoke",      "sang karaoke!",   Fun,     -20,  5, 1},
    {"Concert!",     "got autograph!",  Fun,     -24,  6, 2},
    {"Robot lab",    "built a robot!",  Fun,     -22,  5, 2},
    {"PC build",     "built a PC!",     Fun,     -20,  5, 2},
    {"Soldering",    "soldered PCB!",   Fun,     -18,  4, 2},
    {"RC plane",     "flew RC plane!",  Fun,     -20,  4, 1},
    {"RC car",       "drove RC car!",   Fun,     -20,  4, 1},
    {"Paragliding",  "paragliding!",    Fun,     -24,  6, 2},
    {"Pilot flight", "flew airplane!",  Fun,     -24,  5, 2},
    {"Quantum uni",  "quantum class!",  Fun,     -20,  6, 2},
    {"Jazz club",    "live jazz!",      Fun,     -20,  4, 1},
    {"Planetarium",  "planetarium!",    Fun,     -20,  2, 1},
    {"Balloon",      "hot air balloon", Fun,     -24,  4, 2},
    // Uncommon / world travel, 7 wonders & VIP encounters (54..71)
    {"Met the Pope", "met the Pope!",   Uncommon,-28,  3, 3},
    {"Dalai Lama",   "met Dalai Lama",  Uncommon,-28,  2, 3},
    {"US President", "met President!",  Uncommon,-28,  4, 3},
    {"Elon Musk",    "met Elon Musk!",  Uncommon,-28,  4, 3},
    {"Greenwich",    "at Greenwich!",   Uncommon,-22,  4, 2},
    {"Hawaii",       "aloha Hawaii!",   Uncommon,-26,  4, 2},
    {"Japan",        "visited Japan!",  Uncommon,-26,  5, 2},
    {"China",        "visited China!",  Uncommon,-26,  5, 2},
    {"Spain",        "visited Spain!",  Uncommon,-24,  5, 2},
    {"France",       "visited France",  Uncommon,-24,  5, 2},
    {"Italy",        "visited Italy!",  Uncommon,-24,  5, 2},
    {"Portugal",     "at Portugal!",    Uncommon,-24,  5, 2},
    {"Germany",      "at Germany!",     Uncommon,-24,  5, 2},
    {"Greece",       "visited Greece",  Uncommon,-24,  5, 2},
    {"Egypt",        "visited Egypt!",  Uncommon,-26,  5, 2},
    {"7 Wonders",    "saw 7 Wonders!",  Uncommon,-30,  6, 3},
    {"Machu Picchu", "Machu Picchu!",   Uncommon,-28,  7, 3},
    {"Taj Mahal",    "saw Taj Mahal!",  Uncommon,-28,  5, 3},
};

const Info &info(uint8_t kind) {
  return TABLE[kind % COUNT];
}

uint8_t pick(uint32_t &rng, int hour) {
  rng = rng * 1664525u + 1013904223u;
  const uint32_t r = (rng >> 16) % 100u;
  // Weighted tiers: 35% mundane, 30% common, 23% fun, 12% uncommon/epic
  int base = r < 35 ? 0 : r < 65 ? 18 : r < 88 ? 36 : 54;
  if (hour >= 19 && r >= 60) base = (r & 1) ? 36 : 54;
  rng = rng * 1664525u + 1013904223u;
  return uint8_t(base + int((rng >> 16) % 18u));
}

const uint8_t PLACE[PLACES] = {
    ParkWalk,    Aquarium,      FarmersMarket, Cinema,
    Museum,      BotanicalGarden, Bowling,     Campfire,    Hiking,      Sightseeing,  Planetarium, PoolParty,
    Snorkeling,  JazzClub,      Snowboarding,  HotAirBalloon,
    VisitItaly,  VisitFrance,   VisitJapan,    VisitSpain,  VisitHawaii, VisitEgypt,   VisitGreece, VisitMachuPicchu};

static int needs(int i) { return i < 4 ? 0 : (i - 3) * 4; }
int wait(const Game &g, int i) { return std::max(0, needs(i) - int(g.outings)); }
bool open(const Game &g, int i) { return wait(g, i) == 0 && (i < NEAR || stage(g) >= Grown); }

static void start(Game &g, uint8_t kind);

void menu(Game &g) {
  start(g, PLACE[0]);
  g.activity.menu = true;
}

// C to the next, B down a row (five a row, the arrow is the last), A goes
static bool choose(Game &g, float dt, bool a, bool b, bool c) {
  State &st = g.activity;
  st.idle = (a || b || c) ? 0.f : st.idle + dt;
  if (b || c) {
    st.sel = uint8_t((st.sel + (b ? 5 : 1)) % (PLACES + 1));
    g.sound = Sound::Chat;
  }
  if (st.idle >= 10.f || (a && st.sel == PLACES)) {
    end_scene(g);
    return false;
  }
  if (a && open(g, st.sel)) {
    enter(g, PLACE[st.sel]);
    g.sound = Sound::Happy;
  }
  return true;
}

void enter(Game &g, uint8_t kind) {
  const bool along = comes_along(g);  // asked before the scene begins
  start(g, kind);
  g.activity.along = along;
  if (along) share(g);
}

static void start(Game &g, uint8_t kind) {
  g.errand = Go::None;  // or he walks straight back in when it closes
  g.card = 0;
  g.scene = Scene::Activity;
  g.scene_t = 0;
  g.activity = State{};
  g.activity.kind = uint8_t(kind % COUNT);
  g.touched = true;
}

bool update(Game &g, const Input &in, float dt, bool a, bool b, bool c) {
  if (g.activity.menu) return choose(g, dt, a, b, c);
  if (b || c) {
    end_scene(g);
    return false;
  }
  State &st = g.activity;
  st.t += dt;
  st.action_t = std::max(0.f, st.action_t - dt);

  if (a) {
    st.action_t = 0.6f;
    st.hits++;
    g.heart = 1.2f;
    g.sound = (st.kind == Casino || st.kind == TargetRange || st.kind == Bowling || st.kind == OpenSmileBox || st.kind == ConcertAutograph)
                  ? Sound::Gift
                  : Sound::Happy;
  }

  if (st.t >= 18.f) {
    const Info &inf = info(st.kind);
    g.fun = std::clamp(g.fun + float(inf.fun_delta), 0.f, 100.f);
    g.energy = std::clamp(g.energy + float(inf.energy_delta), 0.f, 100.f);
    if (inf.shells > 0) shop::earn(g, in, shop::Pay::Trip);
    g.cheer = 2.f;
    if (g.outings < UINT16_MAX) g.outings++;
    g.touched = true;
    end_scene(g);
    return false;
  }
  return true;
}

}  // namespace activity
