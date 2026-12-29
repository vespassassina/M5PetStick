#include "save.h"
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
struct V4 { V3 base; float trip, span; uint16_t finds; uint8_t place, way[2], early, card, spare; };  // V3 and the sea
static_assert(sizeof(V1) == 16 && sizeof(V2) == 40 && sizeof(V3) == 48 && sizeof(V4) == SAVE_SIZE && std::is_trivially_copyable<V4>::value, "save layout");
float sane(float v, float lo, float hi, float other) { return std::isfinite(v) ? std::fmin(hi, std::fmax(lo, v)) : other; }
}  // namespace

void pack(const Game &g, int64_t when, uint8_t *out) {
  V4 s = {{4, uint8_t(g.species), g.nap, g.inside, g.hunger, g.energy, g.fun, g.love, g.x, g.grass, uint32_t(g.life), when,
          g.fed, g.fetched, g.petted, g.kept, g.seen},
          g.trip, g.span, g.finds, g.place, {g.way[0], g.way[1]}, g.early, g.card, 0};
  memcpy(out, &s, sizeof s);
}

template <class T> static void common(const T &s, Game &n, int64_t &when) {  // versions 2 to 4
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
  if (len < 2 || in[1] > 2) return false;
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
  } else if ((in[0] == 3 && len == sizeof(V3)) || (in[0] == 4 && len == sizeof(V4))) {
    V4 all = {};
    memcpy(&all, in, len);
    const V3 &s = all.base;
    n.inside = s.inside;
    common(s, n, when);
    n.life = std::fmin(s.life, 100 * 365 * 86400.);  // a broken save is not older than 100 years
    n.fed = s.fed;
    n.fetched = s.fetched;
    n.petted = s.petted;
    n.kept = s.kept | 1;
    n.seen = s.seen > 3 ? 3 : s.seen;
    if (in[0] == 4) {
      n.trip = sane(all.trip, 0, 7200, 0);
      n.span = sane(all.span, n.trip, 7200, n.trip);
      n.finds = all.finds & ((1 << FINDS) - 1);
      n.place = all.place < NOWHERE ? all.place : NOWHERE;
      for (int i = 0; i < 2; i++) n.way[i] = all.way[i] % NOWHERE;
      n.early = all.early && n.trip > 0;
      n.card = all.card <= FINDS ? all.card : 0;
    }
  } else {
    return false;
  }
  g = n;
  return true;
}
