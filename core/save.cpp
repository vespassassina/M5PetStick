#include "save.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <type_traits>

namespace {
struct V1 { uint8_t version, species; float hunger; int64_t when; };
struct V2 { uint8_t version, species, nap, spare; float hunger, energy, fun, love, x, grass, spare2; int64_t when; };
struct V3 {  // V2 and his home; the first 28 bytes are the same
  uint8_t version, species, nap, inside;
  float hunger, energy, fun, love, x, grass;
  uint32_t life;
  int64_t when;
  uint16_t fed, fetched, petted;
  uint8_t kept, seen;
};
struct V4 { V3 base; float trip, span; uint16_t finds; uint8_t place, way[2], early, card, trophies; };  // V3 and the sea
struct V5 { V4 base; int8_t trait[3]; uint8_t form, habit[int(Act::Count)]; uint16_t cooked, caught, trips; };  // V4 and who he became
struct V6 { V5 base; Life life; };  // V5 and the rest of his life
struct V7 { V6 base; uint32_t id, spare; };  // V6 and his own number
struct V8 { V7 base; uint8_t fond[HOBBIES], item[3], praised_day, spare[6]; };  // V7, what praise taught, his menus
struct V9 { V8 base; tree::Tree tree; uint8_t spare[2]; };  // V8 and his tree
struct V10 { V9 base; journey::Trip journey; journey::Album trip_album; uint8_t spare[4]; };  // V9 and long trips
struct V11 { V10 base; shop::State shop; };  // V10 and shells/wardrobe
struct V12 { V11 base; uint16_t place_finds; uint8_t pisa_visited; uint8_t spare12[5]; };  // V11 and walkable place finds (Sprint 18)
struct V13 { V12 base; uint16_t critters; uint16_t walk_bank; uint8_t wishes; uint8_t spare13[3]; };  // V12 and Critter Dex + Sky Wishes (Sprint 29)
// V14 has V13's layout: two of its spare bytes are his weight (signed) and fitness
// V15 too: one more is how lonely he is, and a spare one of V8 how much he loves you
static_assert(sizeof(V1) == 16 && sizeof(V2) == 40 && sizeof(V3) == 48 && sizeof(V4) == 64 && sizeof(V5) == 80 && sizeof(V6) == 136 && sizeof(V7) == 144 && sizeof(V8) == 160 && sizeof(V9) == 440 && sizeof(V10) == 776 && sizeof(V11) == 808 && sizeof(V12) == 816 && sizeof(V13) == SAVE_SIZE && std::is_trivially_copyable<V13>::value, "save layout");
float sane(float v, float lo, float hi, float other) { return std::isfinite(v) ? std::fmin(hi, std::fmax(lo, v)) : other; }
Kin known(Kin k) { return k < SPECIES * COATS ? k : NOBODY; }
Life whole_life(Life l) {  // nothing in it can hurt
  l.coat %= COATS;
  l.house = std::min<uint8_t>(l.house, 3);
  l.stage = std::min<uint8_t>(l.stage, Elder);
  l.caps = std::min<uint8_t>(l.caps, 8);
  l.ship = l.ship != 0;
  l.nobody = l.nobody != 0;
  l.paints = std::min<uint8_t>(l.paints, 4);
  l.sweet = known(l.sweet);
  for (Kin &k : l.friends) k = known(k);
  for (Kin &k : l.heir) k = known(k);
  l.pasts = std::min<uint8_t>(l.pasts, PAST);
  for (int i = 0; i < l.pasts; i++) if (known(l.past[i]) == NOBODY) l.past[i] = 0;
  l.kids = std::min<uint8_t>(l.kids, KIDS);
  for (int i = 0; i < l.kids; i++) if (known(l.kid[i]) == NOBODY) l.kid[i] = 0;
  l.photo = l.photo != 0;
  if (l.sweet == NOBODY) l.wed = 0;
  l.dates = l.sweet == NOBODY ? 0 : std::min<uint8_t>(l.dates, DATES);
  if (!l.wed) l.kids = 0;
  return l;
}
}  // namespace

void pack(const Game &g, int64_t when, uint8_t *out) {
  V6 s = {{{{17, uint8_t(g.species), g.nap, g.inside, g.hunger, g.energy, g.fun, g.love, g.x, g.grass, uint32_t(g.life), when,
          g.fed, g.fetched, g.petted, g.kept, g.seen},
          g.trip, g.span, g.finds, g.place, {g.way[0], g.way[1]}, g.early, g.card, g.trophies},
          {g.trait[0], g.trait[1], g.trait[2]}, g.form, {}, g.cooked, g.caught, g.trips}, g.l};
  memcpy(s.base.habit, g.habit, sizeof s.base.habit);
  s.life.nobody = g.screen == Screen::Eggs || g.screen == Screen::Hatch;
  V13 thirteen = {{{{{{{s, g.id, 0}, {}, {}, g.praised_day, {}}, g.tree, {}}, g.journey, g.trip_album, {}}, g.shop}, g.place_finds, g.pisa_visited, {}}, g.critters, g.walk_bank, g.wishes, {uint8_t(int8_t(std::lround(g.weight))), uint8_t(std::lround(g.fit)), uint8_t(std::lround(g.lonely))}};
  V8 &v = thirteen.base.base.base.base.base;
  memcpy(v.fond, g.fond, sizeof v.fond);
  memcpy(v.item, g.item, sizeof v.item);
  v.spare[0] = uint8_t(std::lround(g.bond));
  uint8_t *gift = thirteen.base.spare12;
  gift[0] = g.gift_year;
  gift[1] = uint8_t(g.gifts);
  gift[2] = uint8_t(g.gifts >> 8);
  gift[3] = uint8_t(g.outings);  // V17: the rest of V12's spare
  gift[4] = uint8_t(g.outings >> 8);
  memcpy(out, &thirteen, sizeof thirteen);
}

template <class T> static void common(const T &s, Game &n, int64_t &when) {  // versions 2 to 6
  n.nap = s.nap;
  n.hunger = sane(s.hunger, 0, 100, n.hunger);
  n.energy = sane(s.energy, 0, 100, n.energy);
  n.fun = sane(s.fun, 0, 100, n.fun);
  n.love = sane(s.love, 0, 100, n.love);
  n.x = n.goal = n.inside ? sane(s.x, DOOR, ROOM - 30, DOOR) : sane(s.x, 60, WORLD - 60, n.x);
  n.grass = sane(s.grass, 0, 1, 0);
  when = s.when;
}

bool unpack(const uint8_t *in, size_t len, Game &g, int64_t &when) {
  if (len < 2 || in[1] >= SPECIES) return false;
  Game n;
  n.rng = g.rng;
  n.screen = Screen::Island;
  n.species = in[1];
  if (in[0] == 1 && len == sizeof(V1)) {
    V1 s;
    memcpy(&s, in, sizeof s);
    n.hunger = sane(s.hunger, 0, 100, n.hunger);
    when = s.when;
  } else if (in[0] == 2 && len == sizeof(V2)) {
    V2 s;
    memcpy(&s, in, sizeof s);
    common(s, n, when);
  } else if ((in[0] == 3 && len == sizeof(V3)) || (in[0] == 4 && len == sizeof(V4)) || (in[0] == 5 && len == sizeof(V5)) || (in[0] == 6 && len == sizeof(V6)) || (in[0] == 7 && len == sizeof(V7)) || (in[0] == 8 && len == sizeof(V8)) || (in[0] == 9 && len == sizeof(V9)) || (in[0] == 10 && len == sizeof(V10)) || (in[0] == 11 && len == sizeof(V11)) || (in[0] == 12 && len == sizeof(V12)) || (in[0] >= 13 && in[0] <= 17 && len == sizeof(V13))) {
    V13 thirteen = {};
    memcpy(&thirteen, in, len);
    const V12 &twelve = thirteen.base;
    const V11 &eleven = twelve.base;
    const V10 &ten = eleven.base;
    const V9 &nine = ten.base;
    const V8 &v = nine.base;
    n.tree = nine.tree;
    tree::mend(n.tree);
    if (in[0] >= 10) {
      n.journey = ten.journey;
      n.trip_album = ten.trip_album;
      journey::mend(n.journey, n.trip_album);
      if (n.journey.afterglow) n.glow_t = 43200.f;
    }
    if (in[0] >= 11) {
      n.shop = eleven.shop;
      shop::mend(n.shop);
    }
    if (in[0] >= 12) {
      n.place_finds = twelve.place_finds & 0x01FF;
      n.pisa_visited = twelve.pisa_visited != 0;
    }
    if (in[0] >= 13) {
      n.critters = thirteen.critters & ((1u << CRITTERS) - 1);
      n.walk_bank = std::min<uint16_t>(thirteen.walk_bank, 5000);
      n.wishes = thirteen.wishes;
    }
    if (in[0] >= 14) {  // in what was spare before
      n.weight = std::max(-100, std::min(100, int(int8_t(thirteen.spare13[0]))));
      n.fit = std::min<int>(100, thirteen.spare13[1]);
    }
    if (in[0] >= 15) {
      n.lonely = std::min<int>(100, thirteen.spare13[2]);
      n.bond = std::min<int>(100, v.spare[0]);
    }
    if (in[0] >= 16) {
      n.gift_year = twelve.spare12[0] % 100;
      n.gifts = uint16_t(twelve.spare12[1] | twelve.spare12[2] << 8);
    }
    if (in[0] >= 17) n.outings = uint16_t(twelve.spare12[3] | twelve.spare12[4] << 8);
    n.id = v.base.id;
    for (int i = 0; i < HOBBIES; i++) n.fond[i] = std::min<int>(100, v.fond[i]);
    for (int i = 0; i < 3; i++) n.item[i] = v.item[i] % ITEMS[i];
    n.praised_day = v.praised_day;
    const V6 &full = v.base.base;
    const V5 &whole = full.base;
    const V4 &all = whole.base;
    const V3 &s = all.base;
    n.inside = s.inside;
    common(s, n, when);
    n.life = std::fmin(s.life, 100 * 365 * 86400.);  // a broken save is not older than 100 years
    n.fed = s.fed;
    n.fetched = s.fetched;
    n.petted = s.petted;
    n.kept = s.kept | 1;
    n.seen = s.seen > 3 ? 3 : s.seen;
    if (in[0] >= 4) {
      n.trip = sane(all.trip, 0, 7200, 0);
      n.span = sane(all.span, n.trip, 7200, n.trip);
      n.finds = all.finds & ((1 << FINDS) - 1);
      const bool air = in[0] >= 6 && all.way[0] >= CITY;  // both by plane or both by boat
      for (int i = 0; i < 2; i++) n.way[i] = air ? CITY + (all.way[i] + CITIES * 8 - CITY) % CITIES : all.way[i] % NOWHERE;
      n.place = all.place < CITY + CITIES && (all.place > NOWHERE) == air ? all.place : NOWHERE;
      n.early = all.early && n.trip > 0;
      n.card = all.card <= FINDS + (in[0] >= 6 ? CITIES + (in[0] >= 12 ? 1 : 0) : 0) ? all.card : 0;
      if (journey::active(n)) n.trip = 0;
    }
    if (in[0] >= 5) {
      for (int i = 0; i < 3; i++) n.trait[i] = std::max<int>(-100, std::min<int>(100, whole.trait[i]));
      for (int i = 0; i < int(Act::Count); i++) n.habit[i] = std::min<int>(100, whole.habit[i]);
      n.form = whole.form <= 2 ? whole.form : 0;
      n.trophies = all.trophies & 15;
      n.cooked = whole.cooked;
      n.caught = whole.caught;
      n.trips = whole.trips;
    }
    if (in[0] >= 6) {
      n.l = whole_life(full.life);
      if (n.l.nobody) { n.screen = Screen::Eggs; n.trip = n.span = 0; n.card = 0; }
    }
  } else {
    return false;
  }
  if (in[0] < 6) {  // he is what his age says, without a party
    n.l.stage = uint8_t(stage(n));
    n.l.ship = n.l.stage == Elder;
    n.touched = true;
  }
  if (in[0] < 5) {  // from before he had a character
    seed_traits(n);
    for (int i = 0; i < FINDS; i++) n.trips += n.finds >> i & 1;
    n.touched = true;
  }
  n.unnumbered = !n.id;
  if (in[0] < 9 && n.screen == Screen::Island) {  // older than the tree
    tree::from_before(n);
    n.touched = true;
  }
  if (in[0] < 11 && n.screen == Screen::Island) {  // SH7: shells once for what he did before the shop
    shop::from_before(n);
    n.touched = true;
  }
  g = n;
  g.young = uint8_t(young(g));
  return true;
}
