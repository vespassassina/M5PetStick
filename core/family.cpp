// The one he loves, and the small ones.
#include "draw.h"
#include "life.h"

#include <algorithm>
#include <cmath>

namespace draw {
void little(Canvas &c, Kin k, int x, int foot, int age, bool asleep, bool moving, int dir, float t) {  // a child, feet on `foot`
  const Look l = look(k);
  const int sp = k / COATS % SPECIES, r = 5 + (age >= 2) + (age >= 5) + (age >= 9), hop = moving ? std::abs(int(3 * std::sin(t * 11))) : 0;
  const int y = foot - r - 1 - hop;
  c.rect(x - r / 2 - 2, foot - 1 - hop, 3, 2, l.mark);
  c.rect(x + r / 2, foot - 1 - hop, 3, 2, l.mark);
  for (int s : {-1, 1}) switch (sp) {  // enough of an ear to know whose
      case 0: c.oval(x + s * 2, y - r - 2, 1, 1, k % COATS == 2 ? C(0x69b84a) : l.mark); break;
      case 1: case 6: case 7: for (int i = 0; i < 4; i++) c.rect(x + s * (r - 2) - i / 2, y - r - 2 + i, i + 1, 1, l.mark); break;
      case 2: c.oval(x + s * (r - 1), y - r + 1, 2, 2, l.body); break;
      case 3: c.rect(x + s * 2 - (s < 0), y - r - 4, 2, 6, l.body); break;
      case 4: c.rect(x + s * (r - 1), y - r - 1, 1, 4, l.mark); break;
      default: c.rect(x + s * (r + 1) - (s < 0), y, 2, 4, l.mark); break;
    }
  c.oval(x, y, r, r, l.body);
  c.oval(x, y + r / 2, r / 2, r / 2 - 1, l.belly);
  if (k % COATS == 1) { c.rect(x - r / 2, y - r + 1, 2, 1, l.spot); c.rect(x + r - 2, y + 2, 1, 2, l.spot); }
  if (k % COATS == 2) c.rect(x, y - r + 1, 1, 2, WHITE);
  if (asleep || std::fmod(t + 1, 4.f) < .15f) for (int s : {-1, 1}) c.rect(x + s * 3 - 1, y, 3, 1, INK);
  else for (int s : {-1, 1}) { c.rect(x + s * 2 + dir - (s < 0), y - 2, 2, 3, INK); c.rect(x + s * 2 + dir - (s < 0), y - 2, 1, 1, WHITE); }
  if (sp == 5) c.rect(x - 1 + dir, y + 1, 3, 1, C(0xff9d2e));
}

static void basket(Canvas &c, int x, int foot, bool front) {
  if (!front) { c.oval(x, foot - 6, 10, 4, C(0x6b4526)); return; }
  for (int j = 0; j < 7; j++) c.rect(x - 10 + j / 3, foot - 6 + j, 21 - j / 3 * 2, 1, j % 2 ? C(0xb07a42) : C(0xc9945a));
  c.rect(x - 11, foot - 7, 23, 2, C(0xe0b070));
}

void mate(Canvas &c, const Game &g, int x, int y, bool asleep, bool moving, int dir, Face face) {
  const int st = std::max(int(Grown), stage(g));
  creature(c, g.l.sweet, x, y, asleep, moving, false, g.t + 1.3f, dir, face, st);
  dress(c, g.l.sweet, x, y - (moving ? int((g.t + 1.3f) * 8) % 2 : 0), st, asleep, 0);
}

void wedding(Canvas &c, int x, bool n) {  // an arch of flowers over the two
  for (int i = 0; i <= 30; i++) {
    const float a = 3.1416f * i / 30;
    const int fx = x - std::lround(37 * std::cos(a)), fy = 80 - std::lround(27 * std::sin(a));
    c.oval(fx, fy, 3, 3, n ? C(0x2f7a45) : C(0x4fae4a));
  }
  for (int s : {-1, 1}) c.rect(x + s * 37 - 2, 80, 5, 37, n ? C(0x2f7a45) : C(0x4fae4a));
  for (int i = 0; i <= 10; i++) {
    const float a = 3.1416f * i / 10;
    flower(c, x - std::lround(37 * std::cos(a)), 80 - std::lround(27 * std::sin(a)), 3, i % 2 ? WHITE : C(0xff9fc8));
  }
  for (int s : {-1, 1}) for (int i = 0; i < 3; i++) flower(c, x + s * 37, 91 + i * 10, 3, i % 2 ? C(0xff9fc8) : WHITE);
}

void veil(Canvas &c, int x, int y, int side) {
  for (int j = 0; j < 20; j++) c.rect(side > 0 ? x + 9 : x - 10 - j / 3, y - 9 + j, 2 + j / 3, 1, j % 2 ? C(0xe6ecfa) : WHITE);
  for (int i : {-7, 0, 7}) flower(c, x + i, y - 11 + std::abs(i) / 4, 2, i ? WHITE : C(0xff9fc8));
}

void household(Canvas &c, const Game &g, int cam, int px, int py, uint16_t shade) {  // all but him
  if (!mated(g)) return;
  const bool bed = g.asleep && g.inside, feasts = g.party > 0 && g.feast;
  const bool glad = (g.greet > 0 || g.party > 0 || g.dance > 0 || g.cheer > 0) && !g.asleep;
  const int foot = 118;
  int mx = std::lround(g.mate_x) - cam, my = py;
  if (bed) mx = px + 13;
  else {
    my = 104;
    if (feasts) mx = px - 28;
    if (glad) my -= std::abs(int(6 * std::sin(g.t * 9 + (g.dance > 0 ? 0 : 1.5f))));
    if (g.dance > 0) mx += std::lround(6 * std::sin(g.t * 4.5f));
    c.oval(mx, 115, 12, 2, shade);
  }
  mate(c, g, mx, my, g.asleep, g.mate_moving && !bed && !feasts, bed ? 0 : g.mate_dir, g.asleep || glad || std::fmod(g.t, 9.f) < 3 ? Face::Smile : Face::Normal);
  if (feasts && g.wedding) veil(c, mx, my, -1);
  for (int i = 0; i < g.l.kids; i++) {
    const int age = kid_age(g, i);
    if (age < 0 || bed) {  // the egg waits by the bed; there they sleep too
      const int x = g.inside ? BED - 50 - i * 25 - cam : std::lround(g.kid_x[i]) - cam;
      basket(c, x, foot, false);
      if (age < 0) egg(c, g.l.kid[i], x + (std::fmod(g.t, 6.f) < .6f ? int(2 * std::sin(g.t * 20)) : 0), foot - 9, 8);
      else little(c, g.l.kid[i], x, foot - 3, age, true, false, 0, g.t);
      basket(c, x, foot, true);
      continue;
    }
    const int x = std::lround(g.kid_x[i]) - cam;
    c.oval(x, foot, 6, 1, shade);
    little(c, g.l.kid[i], x, foot, age, g.asleep, !g.asleep && (g.kid_moving[i] || glad), g.kid_dir[i], g.t + i * .7f);
  }
}

void portrait(Canvas &c, const Game &g, int px, int py) {  // the family beside him, still
  if (!mated(g)) return;
  mate(c, g, px - 28, py, g.asleep, false, g.snap > 0 ? 0 : 1, Face::Smile);
  static constexpr int AT[KIDS] = {-14, 16, -44};
  for (int i = 0; i < g.l.kids; i++) if (kid_age(g, i) >= 0) little(c, g.l.kid[i], px + AT[i], py + 18, kid_age(g, i), g.asleep, false, 0, g.t + i * .7f);
}

void rug(Canvas &c, int x, bool n) {  // a picnic for two
  for (int j = 0; j < 8; j++) for (int i = 0; i < 12; i++) c.rect(x - 42 + i * 7 - j / 2, 112 + j, 7, 1, (i + j / 3) % 2 ? (n ? C(0x8a3a4a) : C(0xe85a5a)) : (n ? C(0x9aa4c4) : WHITE));
}
}  // namespace draw
