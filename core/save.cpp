#include "save.h"
#include <cmath>
#include <cstring>
#include <type_traits>

namespace {
struct V1 { uint8_t version, species; float hunger; int64_t when; };
struct V2 { uint8_t version, species, nap, spare; float hunger, energy, fun, love, x, grass, spare2; int64_t when; };
static_assert(sizeof(V1) == 16 && sizeof(V2) == SAVE_SIZE && std::is_trivially_copyable<V2>::value, "save layout");
float sane(float v, float lo, float hi, float other) { return std::isfinite(v) ? std::fmin(hi, std::fmax(lo, v)) : other; }
}  // namespace

void pack(const Game &g, int64_t when, uint8_t *out) {
  V2 s = {2, uint8_t(g.species), g.nap, 0, g.hunger, g.energy, g.fun, g.love, g.x, g.grass, 0, when};
  memcpy(out, &s, sizeof s);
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
    n.nap = s.nap;
    n.hunger = sane(s.hunger, 0, 100, n.hunger);
    n.energy = sane(s.energy, 0, 100, n.energy);
    n.fun = sane(s.fun, 0, 100, n.fun);
    n.love = sane(s.love, 0, 100, n.love);
    n.x = n.goal = sane(s.x, 60, WORLD - 60, n.x);
    n.grass = sane(s.grass, 0, 1, 0);
    when = s.when;
  } else {
    return false;
  }
  g = n;
  return true;
}
