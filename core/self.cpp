// What is his own: tastes, quirks, and what praise has taught him. docs/specs/habits.md
#include "inner.h"
#include <algorithm>

static uint32_t mix(uint32_t id, uint32_t salt) {
  uint32_t h = (id ^ salt * 0x9e3779b1u) * 2654435761u;
  h ^= h >> 15;
  h *= 0x2c1b3ccdu;
  return h ^ h >> 12;
}

uint32_t dice(uint32_t seed, uint32_t salt) { return mix(seed, salt); }
uint32_t gene(const Game &g, Gene which) { return g.id ? 10000 + mix(g.id, 300 + uint32_t(which)) % 90000 : 0; }
float pace(const Game &g, Gene which, int what) {
  const uint32_t own = gene(g, which);
  return own ? .7f + mix(own, uint32_t(what)) % 61 / 100.f : 1.f;
}

int taste(const Game &g, Tool t, int item) {
  if (!g.id) return 0;
  const int n = ITEMS[int(t)];
  const uint32_t h = mix(g.id, 1 + uint32_t(t));
  const int loved = int(h % n), disliked = (loved + 1 + int((h >> 8) % (n - 1))) % n;
  return item == loved ? 1 : item == disliked ? -1 : 0;
}

bool has_quirk(const Game &g, Quirk q) {
  if (!g.id) return false;
  const uint32_t h = mix(g.id, 7);
  const Quirk first = Quirk(h % 6);
  Quirk second = Quirk((int(first) + 1 + int((h >> 8) % 5)) % 6);
  auto either = [&](Quirk x) { return first == x || second == x; };
  if (either(Quirk::Bouncy) && either(Quirk::Dawdler)) second = Quirk::Grumpy;
  return q == first || (g.l.stage >= Pupil && q == second);
}

void inner::teach(Game &g, int loved) {  // praise right after something: he does it more
  if (g.taught <= 0 || loved < 0) return;
  uint8_t &h = g.last_hobby >= 0 ? g.fond[g.last_hobby] : g.habit[int(g.last)];
  h = uint8_t(std::min(100, h + (loved ? 30 : 20)));
  g.taught = 0;
  g.praised = g.praised_day = true;
  g.learnt = 1.5f;
}

void inner::older(Game &g, double was) {  // each day without praise, he forgets a little
  for (int days = int(g.life / 86400) - int(was / 86400); days > 0; days--) {
    tree::day(g);
    if (g.praised_day) { g.praised_day = false; continue; }
    for (auto &v : g.habit) v = uint8_t(std::max(0, v - 2));
    for (auto &v : g.fond) v = uint8_t(std::max(0, v - 2));
  }
}
