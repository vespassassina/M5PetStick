#include "draw.h"
#include <cmath>
// Small shows: the fight with a fish, and the times he remembers you are there.
namespace draw {
static float rise(float k) { return 4 * k * (1 - k); }  // 0, 1, 0
static void puff(Canvas &c, float k, int x, int y, int dir, uint16_t col) {
  for (int i = 0; i < 3; i++) {
    const float a = std::fmod(k + i * .33f, 1.f);
    const int r = std::lround(3 * (1 - a));
    if (r > 0) c.oval(x + dir * int(a * 14), y - int(a * (4 + i * 2)), r, r, col);
  }
}
static void splash(Canvas &c, float k, int x, int y, int big) {
  for (int i = -3; i <= 3; i++) {
    const int h = std::lround(rise(k) * (big - std::abs(i) * big / 5));
    c.rect(x + i * (2 + int(k * 3)), y - h, 2, 3, i % 2 ? WHITE : C(0x9fe0f5));
  }
}
static void silver(Canvas &c, int x, int y, int dir) {  // seen against the sea
  c.oval(x, y, 7, 3, C(0xf4f7fb));
  c.rect(x - 5, y + 1, 11, 1, C(0xaab8c8));
  for (int i = 0; i < 4; i++) c.rect(x - dir * (7 + i) - (dir < 0 ? 0 : 1), y - i, 2, i * 2 + 1, C(0xc9d6e4));
  c.rect(x + dir * 4, y - 1, 1, 1, INK);
}
void stars_round(Canvas &c, int x, int y, float t) {  // seeing stars
  for (int i = 0; i < 4; i++) {
    const float a = t * 5 + i * 1.571f;
    const int sx = x + std::lround(15 * std::cos(a)), sy = y + std::lround(4 * std::sin(a));
    c.rect(sx - 2, sy, 5, 1, YELLOW);
    c.rect(sx, sy - 2, 1, 5, YELLOW);
  }
}

// Twenty seconds: a bite, a tug of war, a jump, heels in, a look at you, and the last wild pulls.
Show fight(const Game &g) {
  Show s;
  if (g.lost > 0) {
    const float t = LOST - g.lost;
    s.dx = -std::lround(16 * std::min(1.f, t / .4f));
    s.dy = t < .4f ? -std::lround(14 * rise(t / .4f)) : 3;
    s.face = t < 1.9f ? Face::Dizzy : Face::No;
    s.dir = t < 1.9f ? 0 : 1;
    return s;
  }
  if (g.haul_t > 0 || g.bite <= 0) { s.face = g.haul_t > 0 ? Face::Smile : Face::Normal; return s; }
  const float t = BITE - g.bite;
  if (g.pull_t > 0) {
    s.dx = -std::lround(12 * rise(std::min(1.f, g.pull_t / .7f)));
    s.face = Face::Strain;
    return s;
  }
  const float wild = t > 15 ? 1.4f : t < 1.2f ? .3f : 1;
  s.dx = 3 + std::lround(wild * (6 * std::sin(t * 1.9f) + 1.5f * std::sin(t * 17)));
  s.moving = true;
  s.face = Face::Strain;
  if (t < 1.2f) { s.dy = -std::lround(7 * std::fabs(std::sin(t * 7))); s.face = Face::Wow; }
  else if (leaps(t) >= 0) s.face = Face::Wow;
  else if (t > 8 && t < 10.5f) { s.dx = 8; s.moving = false; }           // heels in
  else if (t > 12 && t < 14) { s.dir = 0; s.face = Face::Wow; }           // help me, will you
  return s;
}
float leaps(float t) {  // 0..1 in the air, below 0: in the water
  for (float at : {4.f, 10.8f, 16.5f}) if (t >= at && t < at + 1) return t - at;
  return -1;
}

void tackle(Canvas &c, const Game &g, int px, int py, int home, bool n) {  // rod, line, water and who is on it
  static constexpr int SEA = 107;
  const uint16_t rod = n ? C(0x8a6a42) : DARK;
  const int bank = home + 35;
  auto stroke = [&](int x0, int y0, int x1, int y1, int sag, int s, uint16_t col) {
    for (int i = 0; i <= 20; i++) c.rect(x0 + (x1 - x0) * i / 20, y0 + (y1 - y0) * i / 20 + std::lround(sag * rise(i / 20.f)), s, s, col);
  };
  if (g.lost > 0) {
    const float t = LOST - g.lost;
    stroke(px + 12, py + 9, px + 34, py + 5, 0, 2, rod);  // dropped
    if (t > .4f) stars_round(c, px, py - 16, t);
    if (t < .5f) puff(c, t * 2, px - 6, 114, -1, C(0xd9c9a0));
    const float up = std::min({1.f, t * 2, g.lost * 2});  // it says goodbye
    silver(c, bank + 4, SEA - std::lround(12 * up) - std::abs(int(3 * std::sin(t * 9))), int(t * 5) % 2 ? 1 : -1);
    c.oval(bank + 4, SEA + 1, 14, 3, n ? C(0x1a3f6e) : C(0x55bce8));  // half of it is under
    splash(c, std::fmod(t * 1.4f, 1.f), bank + 4, SEA, 6);
    return;
  }
  if (g.haul_t > 0) {
    stroke(px + 11, py + 5, px + 19, py - 24, 0, 2, rod);
    const float t = HAUL - g.haul_t;
    if (t < .6f) {  // over he comes, out of the water
      const float k = t / .6f;
      fish(c, bank + 4 + std::lround((px - bank - 4) * k), SEA - std::lround(62 * k + 26 * rise(k)), g.haul - 1, int(t * 14) % 2 ? 1 : -1);
      splash(c, k, bank + 4, SEA, 18);
    }
    return;
  }
  if (g.bite <= 0) {
    const int tx = px + 27, ty = py - 16, by = SEA + int(1.4f * std::sin(g.t * 2));
    stroke(px + 11, py + 5, tx, ty, 0, 2, rod);
    stroke(tx, ty, bank, by - 3, 3, 1, WHITE);
    c.rect(bank - 1, by - 3, 3, 3, RED);
    c.rect(bank - 1, by, 3, 2, WHITE);
    return;
  }
  const float t = BITE - g.bite, leap = leaps(t), pull = g.pull_t > 0 ? rise(std::min(1.f, g.pull_t / .7f)) : 0;
  int fx = bank + 8 - g.pulls * 5 + std::lround(7 * std::sin(t * 1.9f)), fy = SEA + 4;
  if (leap >= 0) { fx += std::lround(6 * leap); fy -= std::lround(38 * rise(leap)); }
  // the rod bends to it, further when it pulls
  const int tx = px + 28 - std::lround(8 * pull), ty = py - 9 - std::lround(12 * pull) + int(t * 20) % 2;
  stroke(px + 11, py + 5, tx, ty, -8, 2, rod);
  stroke(tx + 1, ty + 1, fx, fy, 0, 1, WHITE);
  if (leap >= 0) {
    silver(c, fx, fy, leap < .5f ? 1 : -1);
    for (int i = 0; i < 4; i++) c.rect(fx - 9 + i * 6, fy + 6 + int(t * 30 + i * 5) % 9, 1, 2, WHITE);  // it drips
    if (leap < .35f || leap > .7f) splash(c, leap < .35f ? leap / .35f : (leap - .7f) / .3f, fx, SEA + 2, 12);
  } else {
    c.oval(fx, fy, 7, 2, n ? C(0x10294a) : C(0x1a6f9f));  // its shadow
    splash(c, std::fmod(t * 2.3f, 1.f), fx, SEA + 2, t > 15 || pull > 0 ? 13 : 7);
    for (int k : {-1, 1}) c.rect(fx + k * (9 + int(t * 9) % 4) - 2, fy + 2, 5, 1, WHITE);
  }
  if (t > 8 && t < 10.5f) puff(c, std::fmod(t * 2, 1.f), px + 9, 114, 1, C(0xd9c9a0));  // heels
  if (pull > 0) puff(c, 1 - pull, px - 8, 114, -1, C(0xd9c9a0));
  if (t > 6) for (int i = 0; i < 2; i++) {  // sweat
    const float k = std::fmod(t * 1.5f + i * .5f, 1.f);
    c.rect(px - 12 - int(k * 7), py - 9 - int(6 * rise(k)) + i * 3, 2, 3, C(0x9fe0f5));
  }
}
void bite_sign(Canvas &c, const Game &g, int px) {  // what is on, and how far in: three pulls
  const float t = BITE - g.bite;
  bubble(c, px - 18, 40, 36, 26);
  if (t < 1.2f) {
    c.rect(px - 2, 44, 4, 10, RED);
    c.rect(px - 2, 56, 4, 4, RED);
    return;
  }
  fish(c, px, 49 + int(t * 8) % 2, 0, 1);
  for (int i = 0; i < 3; i++) c.rect(px - 9 + i * 7, 58, 4, 4, i < g.pulls ? RED : C(0xc9c9c9));
}
}  // namespace draw
