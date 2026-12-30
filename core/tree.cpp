// The tree: born with a little, made by living. docs/specs/personality.md
#include "inner.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace tree {
namespace {
using namespace id;
constexpr Thing THINGS[] = {
#define W(i, why)
#define T(i, name, parent, f) {name, parent, Feed::f},
#include "twigs.def"
#undef W
#undef T
};
constexpr const char *WHY[] = {
#define W(i, why) why,
#define T(i, name, parent, f)
#include "twigs.def"
#undef W
#undef T
};
static_assert(sizeof THINGS / sizeof *THINGS == id::Count && int(id::Count) < int(TEMPER), "catalogue");

constexpr int TEMPERS = 5, STEP = 3, A_DAY = 3, DRIFT = 2, KEEPS = 5;

struct Lean { Feed f; uint8_t axis; int8_t way; };  // what turns his temper, and which way
constexpr Lean LEANS[] = {
    {Feed::Fly, 0, 1},    {Feed::Boat, 0, 1},    {Feed::Storm, 0, 1},   {Feed::Fish, 0, 1},    {Feed::Sofa, 0, -1},
    {Feed::Dance, 1, 1},  {Feed::Ball, 1, 1},    {Feed::Kite, 1, 1},    {Feed::Sofa, 1, -1},   {Feed::Shelf, 1, -1},
    {Feed::Fire, 1, -1},  {Feed::Paint, 1, -1},  {Feed::Stars, 1, -1},  {Feed::Fish, 1, -1},
    {Feed::Out, 2, 1},    {Feed::City, 2, 1},    {Feed::School, 2, 1},  {Feed::Stars, 2, 1},   {Feed::Stove, 2, -1},
    {Feed::Fire, 2, -1},
    {Feed::Pat, 3, 1},    {Feed::Friend, 3, 1},  {Feed::Letter, 3, 1},  {Feed::Dance, 3, 1},   {Feed::Paint, 3, -1},
    {Feed::Fish, 3, -1},  {Feed::Stars, 3, -1},
    {Feed::Brush, 4, 1},  {Feed::Shelf, 4, 1},   {Feed::Garden, 4, 1},  {Feed::Cake, 4, -1},   {Feed::Ball, 4, -1},
};

uint32_t mix(uint32_t id, uint32_t salt) {
  uint32_t h = (id ^ salt * 0x9e3779b1u) * 2654435761u;
  h ^= h >> 15;
  h *= 0x2c1b3ccdu;
  return h ^ h >> 12;
}
int today(const Game &g) { return std::min(0x3fff, int(g.life / 86400) + 1); }
int times(const Tree &t, int i) { return t.fed[i / 4] >> (i % 4 * 2) & 3; }
void count(Tree &t, int i, int v) { t.fed[i / 4] = uint8_t((t.fed[i / 4] & ~(3 << (i % 4 * 2))) | v << (i % 4 * 2)); }
int slot(const Tree &t, int id) {
  for (int i = 0; i < t.n; i++)
    if (t.twig[i].thing == id) return i;
  return -1;
}
void remove(Tree &t, int i) {
  const int last = --t.n;
  t.twig[i] = t.twig[last];
  count(t, i, times(t, last));
  count(t, last, 0);
}
bool holds(const Tree &t, int id) {  // something grows on it
  for (int i = 0; i < t.n; i++)
    if (THINGS[t.twig[i].thing].parent == id) return true;
  return false;
}
int room(Tree &t) {  // a free slot; when full, the weakest makes room
  if (t.n < CAP) return t.n++;
  int out = -1, low = 1000;
  for (int i = 0; i < t.n; i++) {
    const Twig &w = t.twig[i];
    const int v = std::abs(w.s) + (w.day() ? 200 : 0);
    if (w.thing >= TEMPERS && !holds(t, w.thing) && v < low) low = v, out = i;
  }
  count(t, out, 0);
  return out;
}
int put(Tree &t, int id, int s, From from, int day) {
  const int i = room(t);
  t.twig[i] = {uint8_t(id), int8_t(s), uint16_t(int(from) << 14 | day)};
  return i;
}
int need(int d) { return d <= 2 ? 1 : d == 3 ? 3 : 10; }
bool old_enough(const Game &g, int d) { return d <= 2 || g.l.stage >= (d == 3 ? Pupil : Grown); }
void sprout(Game &g, Twig &w) {
  if (w.day()) return;
  const int d = depth(w.thing), p = THINGS[w.thing].parent;
  if (std::abs(w.s) < STEP * need(d) || !old_enough(g, d)) return;
  if (p < TEMPER && !find(g, p)) return;
  w.when = uint16_t(int(From::Lived) << 14 | today(g));
  g.touched = true;
}
void sprout_all(Game &g) {
  for (int pass = 0; pass < 2; pass++)
    for (int i = 0; i < g.tree.n; i++) sprout(g, g.tree.twig[i]);
}
void temper(Game &g) {  // bold, lively and curious live in g.trait; the twigs show them
  Tree &t = g.tree;
  for (int k = 0; k < 3; k++) {
    int i = slot(t, k);
    if (i < 0) i = put(t, k, 0, From::Born, 1);
    t.twig[i].s = g.trait[k];
  }
}
void lean(Game &g, Feed f) {
  Tree &t = g.tree;
  for (const Lean &l : LEANS) {
    if (l.f != f) continue;
    int i = slot(t, l.axis);
    if (i < 0) i = put(t, l.axis, l.axis < 3 ? g.trait[l.axis] : 0, From::Born, 1);
    if (times(t, i) >= DRIFT) continue;
    count(t, i, times(t, i) + 1);
    const int v = std::clamp((l.axis < 3 ? g.trait[l.axis] : t.twig[i].s) + l.way, -100, 100);
    t.twig[i].s = int8_t(v);
    if (l.axis < 3) g.trait[l.axis] = int8_t(v);
  }
}
int liked(const Game &g, Feed f, int *step) {  // +1 or -1: how this goes down with him
  *step = STEP;
  const int i = int(f) - int(Feed::Apple);
  if (i >= 0 && i < ITEMS[0] + ITEMS[1] + ITEMS[2]) {
    const Tool row = i < 6 ? Tool::Apple : i < 10 ? Tool::Hand : Tool::Ball;
    const int v = taste(g, row, i < 6 ? i : i < 10 ? i - 6 : i - 10);
    if (v > 0) *step = STEP + 1;
    return v < 0 ? -1 : 1;
  }
  if (f == Feed::Storm) return g.trait[0] >= 0 ? 1 : -1;
  if (f == Feed::Rain || f == Feed::Snow || f == Feed::Fog) return g.id && mix(g.id, 20 + int(f)) % 3 == 0 ? -1 : 1;
  return 1;
}
void grow(Game &g, int id, int s) {  // one time more, at most A_DAY a day
  Tree &t = g.tree;
  int i = slot(t, id);
  if (i < 0) i = put(t, id, 0, From::Lived, 0);
  if (times(t, i) >= A_DAY) return;
  count(t, i, times(t, i) + 1);
  const uint32_t own = gene(g, Gene::Tree);  // a gift for some things: they take quicker
  if (own && id >= TEMPERS && dice(own, uint32_t(id)) % 4 == 0) s += s > 0 ? 1 : -1;
  Twig &w = t.twig[i];
  w.s = int8_t(std::clamp(w.s + s, -100, 100));
  sprout(g, w);
}
void give(Game &g, int id, int s, From from) {  // shown at once, with what holds it
  const int p = THINGS[id].parent;
  if (p < TEMPER && slot(g.tree, p) < 0) give(g, p, std::abs(s), from);
  const int i = slot(g.tree, id);
  const int day = from == From::Born ? 1 : today(g);
  if (i < 0) put(g.tree, id, s, from, day);
  else if (std::abs(s) > std::abs(g.tree.twig[i].s)) g.tree.twig[i].s = int8_t(s);
}
}  // namespace

const Thing &thing(int i) { return THINGS[i]; }
int depth(int i) { return THINGS[i].parent >= TEMPER ? 2 : 1 + depth(THINGS[i].parent); }

const char *why(const Twig &t) {
  if (t.thing < TEMPERS) return WHY[int(Feed::Temper)];
  if (t.from() == From::Born) return "born that way";
  if (t.from() == From::Before) return "from before the tree";
  return WHY[int(THINGS[t.thing].feed)];
}

void feed(Game &g, Feed f) {
  if (f == Feed::None || f == Feed::Temper) return;
  lean(g, f);
  int step;
  const int way = liked(g, f, &step);
  for (int i = TEMPERS; i < id::Count; i++) {  // parents come first in the list
    if (THINGS[i].feed != f) continue;
    const int p = THINGS[i].parent;
    if (p < TEMPER && THINGS[p].feed == Feed::None) grow(g, p, step);  // a group: interest, liked or not
    if (p >= TEMPER || find(g, p)) grow(g, i, way * step);
  }
}

void born(Game &g) {
  g.tree = {};
  for (int k = 0; k < 3; k++) g.trait[k] = int8_t(int(mix(g.id, 100 + k) % 181) - 90);
  temper(g);
  for (int k = 3; k < TEMPERS; k++) put(g.tree, k, int(mix(g.id, 100 + k) % 181) - 90, From::Born, 1);
  for (int i = 0; i < ITEMS[0]; i++)
    if (const int v = taste(g, Tool::Apple, i)) give(g, apple + 2 * i, v * (25 + int(mix(g.id, 200 + i) % 20)), From::Born);
  for (int i = 0; i < ITEMS[2]; i++)
    if (taste(g, Tool::Ball, i) > 0) give(g, ball + 2 * i, 25 + int(mix(g.id, 210 + i) % 20), From::Born);
  static constexpr uint8_t WONDERS[] = {m_stars, m_sea, m_robots, m_love, m_bread, m_world, m_fish, m_sky, m_music, m_friends};
  give(g, WONDERS[mix(g.id, 220) % 10], 20 + int(mix(g.id, 221) % 20), From::Born);
}

void from_before(Game &g) {  // read into it once; what it came from stays where it was
  g.tree = {};
  temper(g);
  for (int k = 3; k < TEMPERS; k++) put(g.tree, k, g.id ? int(mix(g.id, 100 + k) % 181) - 90 : 0, From::Born, 1);
  auto had = [&](int i, int s) { if (s >= KEEPS) give(g, i, std::min(100, s), From::Before); };
  static constexpr uint8_t SPOT[] = {sofa, fire, shelf, stove, outdoors, dancing};  // as Act
  for (int i = 0; i < int(Act::Count); i++) had(SPOT[i], g.habit[i]);
  static constexpr uint8_t HOBBY_[] = {painting, gardening, kites, guitar, stargazing, aviation};
  for (int i = 0; i < HOBBIES; i++) had(HOBBY_[i], std::max(int(g.fond[i]), g.l.hobby[i] * 5));
  had(strumming, g.l.hobby[int(Hobby::Guitar)] * 4);
  had(flying, g.l.hobby[int(Hobby::Fly)] * 4);
  had(cooking, g.cooked * 2);
  had(fishing, g.caught * 3);
  had(sums, g.l.stars);
  had(sea, g.trips * 5);
  had(cities, __builtin_popcount(g.l.cities) * 10);
  had(friends, ::friends(g) * 15);
  had(sweetheart, g.l.sweet != NOBODY ? 40 : 0);
  had(family, g.l.wed ? 40 : 0);
  g.touched = true;
}

void day(Game &g) {
  Tree &t = g.tree;
  for (int i = t.n - 1; i >= 0; i--) {
    Twig &w = t.twig[i];
    if (w.thing < TEMPERS || times(t, i)) continue;
    const int floor = w.day() ? KEEPS : 0;  // left long, it fades; it does not fall off
    if (std::abs(w.s) > floor) w.s = int8_t(w.s + (w.s > 0 ? -1 : 1));
    if (!w.day() && !w.s) remove(t, i);
  }
  std::memset(t.fed, 0, sizeof t.fed);
  sprout_all(g);
}

void mend(Tree &t) {
  if (t.n > CAP) t.n = CAP;
  for (int i = t.n - 1; i >= 0; i--) {
    Twig &w = t.twig[i];
    if (w.thing >= id::Count || slot(t, w.thing) != i) { remove(t, i); continue; }
    w.s = int8_t(std::clamp(int(w.s), -100, 100));
    if (w.from() > From::Before) w.when &= 0x3fff;
  }
}

const Twig *find(const Game &g, int i) {
  const int k = slot(g.tree, i);
  return k >= 0 && g.tree.twig[k].day() ? &g.tree.twig[k] : nullptr;
}
int strength(const Game &g, int i) {
  const Twig *w = find(g, i);
  return w ? w->s : 0;
}
int boughs(const Game &g) {
  int n = 0;
  for (int i = 0; i < g.tree.n; i++) n += g.tree.twig[i].day() && depth(g.tree.twig[i].thing) == 2;
  return n;
}
int branches(const Game &g, int limb) {
  int n = 0;
  for (int i = 0; i < g.tree.n; i++) {
    const Twig &w = g.tree.twig[i];
    int p = w.thing;
    while (p < TEMPER) p = THINGS[p].parent;
    n += w.day() && p == limb;
  }
  return n;
}
}
