#include "draw.h"
#include <cmath>
// The world he flies to: eight cities, what he brings home, and the way there.
namespace draw {
namespace {
struct Plan {  // drawn 100 high and stood on x, y at any size; up is up
  Canvas &c;
  int x, y;
  float k;
  int at(float v) const { return int(std::lround(v * k)); }
  void box(float l, float b, float w, float h, uint16_t col) const {
    const int x0 = at(l), x1 = std::max(x0 + 1, at(l + w)), y0 = at(b), y1 = std::max(y0 + 1, at(b + h));
    c.rect(x + x0, y - y1, x1 - x0, y1 - y0, col);
  }
  void disc(float cx, float cy, float rx, float ry, uint16_t col) const { c.oval(x + at(cx), y - at(cy), std::max(1, at(rx)), std::max(1, at(ry)), col); }
  template <class F> void rise(float b, float h, uint16_t col, F half, float mid = 0) const {  // row by row, half as wide as half says
    const int n = std::max(1, at(h));
    for (int i = 0; i < n; i++) { const float f = (i + .5f) / n; const int w = int(std::lround(half(f) * k)); c.rect(x + at(mid) - w, y - at(b) - i - 1, w * 2 + 1, 1, col); }
  }
};
float cone(float w, float f) { return w * (1 - f); }

void paris(const Plan &p, bool n, float t) {
  const uint16_t iron = n ? C(0xb98a3a) : C(0x8a6242), dark = n ? C(0x7a5a2c) : C(0x6a4a34), gap = n ? C(0x1b2140) : C(0xbfe6f7);
  auto leg = [](float f) { return 2 + 30 * std::pow(1 - f, 2.6f); };
  p.rise(0, 92, iron, leg);
  p.rise(0, 24, gap, [](float f) { return 17 * std::sqrt(1 - f * f); });
  p.rise(32, 16, gap, [](float f) { return 5 * (1 - f * .5f); });
  p.box(-22, 26, 44, 5, dark); p.box(-13, 49, 26, 4, dark); p.box(-5, 88, 10, 4, dark);
  p.box(-1, 92, 2, 10, dark);
  if (n) for (int i = 0; i < 9; i++) if ((int(t * 5) + i) % 3 == 0) p.disc((i * 7 % 5 - 2) * (9 - i) * .9f, 6 + i * 10, 1.5f, 1.5f, C(0xfff3b0));
}
void rome(const Plan &p, bool n, float) {
  const uint16_t wall = n ? C(0x8a6a4a) : C(0xe3bf8c), edge = n ? C(0x6a4e38) : C(0xc49a66), hole = n ? C(0xf0b04a) : C(0x7a5236);
  p.box(-54, 0, 108, 36, wall);
  p.box(-54, 36, 76, 18, wall);
  for (int i = 0; i < 4; i++) p.box(22, 36, 16 - i * 4, 4 + i * 4.5f, wall);  // time took a bite
  for (float b : {0.f, 17.f, 35.f, 52.f}) p.box(-55, b, b < 34 ? 110 : 77, 2.5f, edge);
  for (int r = 0; r < 3; r++) for (int i = 0; i < 9; i++) {
    const float cx = -48 + i * 12;
    if (r == 2 && cx > 18) continue;
    const int w = std::max(1, p.at(3)), h = p.at(8);  // an arch
    p.c.rect(p.x + p.at(cx) - w, p.y - p.at(r * 17.5f + 3) - h, w * 2 + 1, h, hole);
    p.disc(cx, r * 17.5f + 11, 3, 3, hole);
  }
}
void newyork(const Plan &p, bool n, float t) {
  const uint16_t far = n ? C(0x2b355c) : C(0x9fb4cc), lit = n ? C(0xffd98a) : C(0xc4d4e4);
  static constexpr int TALL[] = {34, 52, 40, 66, 30, 0, 0, 0, 44, 60, 38, 50, 28};
  for (int i = 0; i < 13; i++) if (TALL[i]) {
    p.box(-66 + i * 10, 0, 9, TALL[i], far);
    for (int j = 6; j < TALL[i] - 4; j += 9) p.box(-64 + i * 10 + (i * 5 + j) % 4, j, 2, 3, lit);
  }
  p.box(-32, 66, 1, 10, far);
  const uint16_t green = n ? C(0x4f9a82) : C(0x7fc4a8), deep = n ? C(0x367060) : C(0x5a9f86), stone = n ? C(0x6f6a62) : C(0xcbbfa6);
  p.box(-17, 0, 34, 7, stone); p.box(-12, 7, 24, 20, stone); p.box(-14, 25, 28, 3, n ? C(0x56524c) : C(0xa89c84));
  p.rise(28, 38, green, [](float f) { return 11 - 4 * f; });
  for (float s : {-6.f, -1.f, 4.f}) p.box(s, 29, 1.5f, 28, deep);
  p.box(-11, 48, 7, 11, deep);  // the book
  for (int i = 0; i < 7; i++) p.box(5 + i * .9f, 60 + i * 4, 4, 5, green);  // the arm
  p.disc(0, 71, 5, 6, green);
  for (int i = -2; i <= 2; i++) p.box(i * 3.2f - 1, 76, 1.6f, 7 - std::abs(i), green);
  p.box(8, 87, 7, 3, C(0xd8a830)); p.disc(11.5f, 93, 3, 4 + (int(t * 6) & 1), C(0xffc23b));
}
void london(const Plan &p, bool n, float) {
  const uint16_t wall = n ? C(0x9a7440) : C(0xd9b46a), edge = n ? C(0x6f522e) : C(0xb08a48), roof = n ? C(0x2c3a4a) : C(0x5a6f80), pane = n ? C(0xffd98a) : C(0x7a5f36);
  p.box(8, 0, 58, 26, wall); p.box(8, 24, 58, 3, edge);
  for (int i = 0; i < 6; i++) { p.box(20 + i * 8, 5, 3, 14, pane); p.rise(27, 7, edge, [](float f) { return cone(1.8f, f); }, 14 + i * 9); }
  p.box(-12, 0, 24, 58, wall);
  for (float s : {-8.f, -3.f, 2.f, 7.f}) p.box(s, 6, 1.6f, 46, edge);
  p.box(-14, 56, 28, 22, wall); p.box(-14, 55, 28, 2, edge); p.box(-14, 77, 28, 2.5f, edge);
  p.disc(0, 67, 9, 9, edge); p.disc(0, 67, 7.6f, 7.6f, n ? C(0xfff3c4) : WHITE);
  p.box(-.8f, 67, 1.6f, 6, INK); p.box(0, 66, 5, 1.6f, INK);
  p.rise(79, 20, roof, [](float f) { return cone(13, f); }); p.box(-.6f, 97, 1.2f, 6, C(0xd8a830));
}
void tokyo(const Plan &p, bool n, float t) {
  p.rise(0, 62, n ? C(0x33406e) : C(0x7f9fc8), [](float f) { return 4 + 46 * std::pow(1 - f, 1.4f); }, -28);
  p.rise(44, 18, n ? C(0xa9b4d0) : WHITE, [](float f) { return 4 + 46 * std::pow(1 - (.71f + f * .29f), 1.4f); }, -28);
  const uint16_t wall = n ? C(0x8a3a30) : C(0xd8503c), roof = n ? C(0x24344a) : C(0x3f5a70), cream = n ? C(0xffd98a) : C(0xfff0d0);
  for (int i = 0; i < 4; i++) {
    const float b = i * 20, w = 17 - i * 2.4f;
    p.box(14 - w, b, w * 2, 12, wall); p.box(14 - w + 3, b + 2, w * 2 - 6, 6, cream); p.box(13, b, 2, 12, wall);
    p.rise(b + 11, 9, roof, [&](float f) { return (w + 9) * (1 - f) + (w - 3) * f; }, 14);
    p.box(14 - w - 11, b + 12, 4, 3, roof); p.box(14 + w + 7, b + 12, 4, 3, roof);
  }
  p.box(13.2f, 80, 1.8f, 18, C(0xd8a830)); for (int i = 0; i < 3; i++) p.box(11.5f, 83 + i * 4, 5, 1.5f, C(0xd8a830));
  const uint16_t pink = n ? C(0xa8708e) : C(0xffb7d0);
  p.box(-46, 0, 3, 18, n ? C(0x3a2a24) : C(0x6a4632));
  for (int i = 0; i < 5; i++) p.disc(-45 + (i * 13 % 23 - 11), 19 + i * 7 % 11, 8, 6, i & 1 ? pink : n ? C(0x8a5a76) : C(0xff9fc0));
  for (int i = 0; i < 4; i++) { const float f = std::fmod(t * .2f + i * .27f, 1.f); p.box(-52 + i * 8 + f * 22, 20 * (1 - f), 1.5f, 1.5f, pink); }
}
void cairo(const Plan &p, bool n, float) {
  const uint16_t lit = n ? C(0x9a7c4a) : C(0xf0cc7c), shade = n ? C(0x6a5434) : C(0xc89a50);
  auto pyramid = [&](float mid, float w, float h) {
    p.rise(0, h, shade, [&](float f) { return cone(w, f); }, mid);
    const int m = std::max(1, p.at(h));
    for (int i = 0; i < m; i++) { const float f = (i + .5f) / m; const int l = int(std::lround(cone(w, f) * p.k)); p.c.rect(p.x + p.at(mid) - l, p.y - i - 1, l + int(l * .35f) + 1, 1, i % 4 ? lit : n ? C(0x8a6e42) : C(0xe0b868)); }
  };
  pyramid(38, 32, 40);
  pyramid(-14, 54, 72);
  const uint16_t cat = n ? C(0x7c6038) : C(0xdca858), dark = n ? C(0x4a3a24) : C(0x9a7038);  // the sphinx
  p.box(12, 0, 46, 5, cat); p.box(30, 5, 26, 9, cat); p.box(28, 5, 9, 22, cat);
  p.rise(12, 18, dark, [](float f) { return 10 - f * 4; }, 30); p.box(25, 13, 10, 14, cat);
  p.box(26, 21, 2, 2, INK); p.box(31, 21, 2, 2, INK); p.box(27, 16, 5, 1.5f, dark);
}
void rio(const Plan &p, bool n, float) {
  const uint16_t hill = n ? C(0x24503a) : C(0x4f9f58), deep = n ? C(0x1c4030) : C(0x3f8448), stone = n ? C(0xb9c0cc) : C(0xf4f0e6), dim = n ? C(0x868ea0) : C(0xcfc8b8);
  p.rise(0, 34, deep, [](float f) { return 26 * std::sqrt(1 - f * f); }, 44);
  p.rise(0, 48, hill, [](float f) { return 7 + 50 * std::pow(1 - f, 1.7f); }, -6);
  for (int i = 0; i < 9; i++) p.disc(-42 + i * 9, 3 + (i * 7) % 9, 5, 4, i & 1 ? deep : hill);
  p.box(-11, 47, 10, 6, dim);
  p.rise(53, 32, stone, [](float f) { return 5.5f - f * 1.5f; }, -6);
  p.box(-34, 78, 56, 5.5f, stone); p.box(-32, 74, 18, 4, dim); p.box(2, 74, 18, 4, dim);  // arms wide open
  p.box(-7, 54, 1.5f, 22, dim); p.disc(-6, 91, 4, 5, stone);
}
void sydney(const Plan &p, bool n, float) {
  const uint16_t steel = n ? C(0x3a4560) : C(0x7d8ca4), sail = n ? C(0xc4c9dc) : C(0xfffaf0), rim = n ? C(0x8a90a8) : C(0xd0cbbf), base = n ? C(0x6a5048) : C(0xc79a80);
  for (int i = -60; i <= 60; i += 1) { const float h = 58 - i * i * .013f; p.box(i, h, 1.4f, 4, steel); if (i % 10 == 0) p.box(i, 18, 1.4f, h - 18, steel); }
  p.box(-66, 16, 132, 4, steel);
  p.box(-56, 0, 104, 9, base); p.box(-60, 0, 112, 4, n ? C(0x4f3c36) : C(0xa87c64));
  auto shell = [&](float l, float w, float h, int dir) {  // a quarter of an egg, standing
    const int m = std::max(1, p.at(h));
    for (int i = 0; i < m; i++) {
      const float f = (i + .5f) / m, reach = w * std::sqrt(1 - f * f), lean = w * .45f * f;
      const float a = dir > 0 ? l + lean : l - lean - reach * (1 - f * .3f), len = reach * (1 - f * .3f);
      const int x0 = p.at(a), x1 = std::max(x0 + 1, p.at(a + len)), y = p.y - p.at(9) - i - 1;
      p.c.rect(p.x + x0, y, x1 - x0, 1, sail);
      p.c.rect(p.x + (dir > 0 ? x0 : x1 - 1), y, 1, 1, rim);
    }
  };
  shell(-46, 26, 24, 1); shell(-32, 32, 36, 1); shell(-14, 38, 48, 1); shell(46, 22, 26, -1);
}
void pisa(const Plan &p, bool n, float) {  // Sprint 18: Leaning Tower of Pisa
  const uint16_t marble = n ? C(0xb8b2a6) : C(0xf5efe0), shade = n ? C(0x888278) : C(0xd6ccb8), arch = n ? C(0x4a4640) : C(0x7a7062);
  for (int tier = 0; tier < 7; tier++) {
    const float lean = tier * 1.8f;
    const float b = tier * 12.f;
    const float w = tier == 6 ? 18.f : 26.f;
    p.box(-w * .5f + lean, b, w, 11.f, marble);
    p.box(-w * .5f + lean - 1.f, b + 10.f, w + 2.f, 2.f, shade);
    const int cols = tier == 6 ? 3 : 5;
    for (int i = 0; i < cols; i++) {
      const float ax = -w * .5f + lean + 2.5f + i * ((w - 5.f) / cols);
      p.box(ax, b + 2.f, 2.2f, 6.f, arch);
    }
  }
}
}  // namespace

void landmark(Canvas &c, int city, int x, int y, int high, bool n, float t) {
  if (city == CITIES) return pisa({c, x, y, high / 100.f}, n, t);
  static constexpr void (*ALL[CITIES])(const Plan &, bool, float) = {paris, rome, newyork, london, tokyo, cairo, rio, sydney};
  ALL[city % CITIES]({c, x, y, high / 100.f}, n, t);
}

void souvenir(Canvas &c, int city, int x, int y) {  // 13x13, stands on y
  const uint16_t gold = C(0xe0a92e), pale = C(0xffd76a);
  switch (city) {
    case 0:  // a little tower
      for (int i = 0; i < 12; i++) { const int w = i < 3 ? 5 - i / 2 : i < 7 ? 2 : i < 10 ? 1 : 0; c.rect(x - w, y - 1 - i, w * 2 + 1, 1, gold); }
      c.rect(x - 2, y - 2, 5, 2, C(0x8a6242)); c.rect(x - 4, y - 5, 9, 1, pale);
      break;
    case 1:  // a helmet with a red brush
      c.oval(x, y - 6, 5, 4, gold); c.rect(x - 5, y - 6, 4, 6, gold); c.rect(x + 2, y - 6, 4, 6, gold); c.rect(x - 1, y - 6, 3, 6, INK); c.rect(x - 4, y - 6, 9, 1, pale);
      c.rect(x - 4, y - 12, 9, 2, RED); c.rect(x - 6, y - 11, 3, 4, RED);
      break;
    case 2:  // a taxi
      c.rect(x - 7, y - 6, 15, 4, YELLOW); c.rect(x - 4, y - 10, 9, 4, YELLOW); c.rect(x - 3, y - 9, 3, 3, C(0x8fd3f4)); c.rect(x + 1, y - 9, 3, 3, C(0x8fd3f4)); c.rect(x - 1, y - 12, 3, 2, WHITE);
      for (int i = 0; i < 7; i++) c.rect(x - 6 + i * 2, y - 4, 1, 1, INK);
      for (int s : {-4, 4}) c.oval(x + s, y - 2, 2, 2, INK);
      break;
    case 3:  // a red bus
      c.rect(x - 7, y - 13, 15, 11, RED);
      for (int j : {-12, -7}) for (int i = 0; i < 4; i++) c.rect(x - 6 + i * 4, y + j, 2, 3, C(0xfff3d6));
      for (int s : {-4, 4}) c.oval(x + s, y - 2, 2, 2, INK);
      break;
    case 4:  // a cat that waves
      c.oval(x, y - 3, 4, 3, WHITE); c.oval(x, y - 8, 4, 3, WHITE); c.rect(x - 4, y - 12, 2, 3, WHITE); c.rect(x + 3, y - 12, 2, 3, WHITE);
      c.rect(x + 5, y - 11, 2, 5, WHITE); c.rect(x - 2, y - 9, 1, 2, INK); c.rect(x + 2, y - 9, 1, 2, INK); c.rect(x - 3, y - 5, 7, 1, RED); c.rect(x - 1, y - 4, 3, 3, gold);
      break;
    case 5:  // a pyramid of gold
      for (int i = 0; i < 10; i++) { const int w = (10 - i) * 7 / 10; c.rect(x - w, y - 1 - i, w * 2 + 1, 1, gold); c.rect(x - w, y - 1 - i, w + 1, 1, pale); }
      break;
    case 6:  // a toucan
      c.oval(x - 2, y - 5, 3, 5, INK); c.oval(x - 1, y - 9, 3, 3, INK); c.rect(x - 1, y - 8, 3, 4, WHITE); c.rect(x + 2, y - 11, 6, 3, C(0xff9a35)); c.rect(x + 6, y - 9, 2, 2, INK); c.rect(x, y - 11, 1, 1, WHITE); c.rect(x - 3, y - 1, 5, 1, gold);
      break;
    case 8:  // leaning tower of Pisa
      for (int i = 0; i < 6; i++) {
        const int lx = x - 3 + i / 2;
        c.rect(lx, y - 2 - i * 2, 6, 2, i % 2 ? WHITE : C(0xd6ccb8));
      }
      c.rect(x, y - 13, 4, 2, gold);
      break;
    default:  // a koala
      for (int s : {-1, 1}) { c.oval(x + s * 5, y - 10, 2, 2, C(0x8f96a6)); c.rect(x + s * 5, y - 10, 1, 1, BLUSH); }
      c.oval(x, y - 3, 4, 3, C(0x8f96a6)); c.oval(x, y - 8, 4, 4, C(0xa6adbc)); c.rect(x - 1, y - 8, 3, 3, INK); c.rect(x - 3, y - 9, 1, 2, INK); c.rect(x + 3, y - 9, 1, 2, INK); c.oval(x, y - 2, 2, 2, C(0xd4d8e2));
  }
}

void ground(Canvas &c, int city, bool n) {
  static constexpr uint32_t DAY[CITIES + 1] = {0x86c765, 0xe8d3ae, 0x5fb3d8, 0xb9bfca, 0x9ccf7a, 0xf2d791, 0x55b4d8, 0x3f9fd0, 0x69b84a};
  static constexpr uint32_t NIGHT[CITIES + 1] = {0x24452f, 0x4a3f38, 0x16345c, 0x343a50, 0x2a4a38, 0x5a4a34, 0x16345c, 0x10305c, 0x24452f};
  const int ci = std::clamp(city, 0, CITIES);
  auto col = [&](uint32_t v) { return C(v); };
  if (!n) { c.rect(0, 0, W, 74, C(0x8fd3f4)); c.oval(60, 27, 8, 8, YELLOW); }
  c.rect(0, 74, W, 26, col(n ? NIGHT[ci] : DAY[ci]));
  c.rect(0, 100, W, H - 100, n ? C(0x3b405c) : C(0xe6dcc6));  // the pavement
  c.rect(0, 100, W, 2, n ? C(0x4c5272) : C(0xfff6e2));
  for (int i = 0; i < 9; i++) c.rect(12 + i * 28, 102, 1, H - 102, n ? C(0x323750) : C(0xd4c8ae));
  c.rect(0, 117, W, 1, n ? C(0x323750) : C(0xd4c8ae));
}

void camera(Canvas &c, int x, int y) {
  c.rect(x - 8, y - 4, 17, 11, INK); c.rect(x - 4, y - 7, 8, 3, INK); c.rect(x - 7, y - 2, 15, 2, C(0x8b93a6));
  c.oval(x, y + 1, 4, 4, C(0xc9cfdc)); c.oval(x, y + 1, 2, 2, C(0x3f7fd0)); c.rect(x + 5, y - 3, 2, 2, YELLOW);
}
namespace {
void town(Canvas &c, const Game &g, const Input &in, Light o) {
  const int city = g.place - CITY;
  constexpr int px = 58, py = 104;
  ground(c, city, o.n);
  Input there = in;
  if (in.out.known) there.sky = in.out.sky;  // the town's own weather
  c.y1 = 74; sky(c, g, there, 0, o.n, o.dusk); c.y1 = H;
  landmark(c, city, 158, 98, 88, o.n, g.t);
  portrait(c, g, px, py);
  creature(c, kin(g), px, py, g.asleep, false, g.talk > 0, g.t, g.snap > 0 ? 0 : 1, g.smile > 0 || g.snap > 0 || (g.heart > 0 && !g.asleep) ? Face::Smile : Face::Normal, stage(g));
  dress(c, kin(g), px, py, stage(g), false, g.form);
  beside_him(c, g, in, px + (mated(g) ? 34 : -32), 118);
  if (g.asleep) for (int i = 0; i < 2; i++) zed(c, px + 14 + i * 8, py - 18 - i * 8 - int(g.t * 2) % 4);
  falling(c, g, there, -100);
  if (g.heart > 0) heart(c, px, py - 26 - int((1.5f - g.heart) * 8));
  else if (in.mail && g.asleep && in.claude != Claude::Waiting) envelope(c, px + 30, 74);
  else if (in.mail && !g.asleep) { bubble(c, px + 16, 54, 26, 22); envelope(c, px + 28, 65); }
  else if (!g.asleep && !o.n && !g.l.photo && g.snap <= 0) { bubble(c, px + 16, 54, 26, 22); camera(c, px + 28, 65); }
  if (g.snap > .45f) c.rect(0, 0, W, H, WHITE);
  else if (g.snap > 0) { c.rect(0, 0, W, 7, WHITE); c.rect(0, H - 7, W, 7, WHITE); c.rect(0, 0, 7, H, WHITE); c.rect(W - 7, 0, 7, H, WHITE); }
}
}  // namespace

void abroad(Canvas &c, const Game &g, const Input &in) {  // there, and the way there and back: always forward
  const Light o = light(in);
  if (in_town(g)) return town(c, g, in, o);
  const bool ask = asking(g);
  const float gone = g.span > 0 ? 1 - g.trip / g.span : 1;
  const bool back = g.early || gone > .5f;
  const float near = std::clamp(back ? 1 - g.trip / (g.span * .3f) : gone / .3f, 0.f, 1.f);  // to where he is going
  sky(c, g, in, int(g.t * 6), o.n, o.dusk, 120);
  c.rect(0, 74, W, H - 74, o.n ? C(0x10305c) : C(0x2a9fd6));
  for (int i = 0; i < 26; i++) c.rect(((i * 71 - int(g.t * (6 + i * 17 % 40))) % 260 + 260) % 260 - 10, 80 + i * 17 % 54, 5 + i % 3 * 3, 1, o.n ? C(0x2b5288) : C(0x7fd0ee));
  if (back && near > .1f) {
    const int s = 6 + int(near * 22);
    c.oval(204, 77, s, std::max(1, s / 6), o.n ? C(0x2a5238) : C(0x69b84a));
    c.rect(204 - s / 3, 76 - s / 3, std::max(1, s / 2), s / 3, o.n ? C(0x4f3926) : C(0xf0dcb8));
    for (int i = 0; i < s / 3; i++) c.rect(202 - s / 3 + i, 76 - s / 3 - i, std::max(1, s / 2 + 4 - i * 2), 1, o.n ? C(0x57241c) : C(0xb5452f));
  } else if (!back && g.place > NOWHERE) {
    const int s = 10 + int(near * 32);
    c.oval(196, 77, s, 3, o.n ? C(0x2a5238) : C(0x69b84a));
    landmark(c, g.place - CITY, 196, 77, s, o.n, g.t);
  }
  for (int i = 0; i < 4; i++) {
    const int x = 280 - int(g.t * (14 + i * 5) + i * 83) % 330, y = (i & 1 ? 104 : 18) + i * 23 % 17;
    c.oval(x, y, 20, 6, o.n ? C(0x39415e) : WHITE); c.oval(x + 9, y - 5, 11, 7, o.n ? C(0x39415e) : WHITE);
  }
  const int px = 92, py = 72 + int(std::lround(3 * std::sin(g.t * 1.3f)));
  for (int i = 0; i < 6; i++) c.rect(px - 34 - i * 10 - int(g.t * 40) % 10, py - 11, 5, 2, o.n ? C(0x8f9bc8) : WHITE);
  if (mated(g)) {  // behind the pilot
    c.y1 = py - 10;
    mate(c, g, px - 24, py - 21, false, false, 1, Face::Smile);
    c.y1 = H;
  }
  plane(c, px, py, .06f * std::cos(g.t * 1.3f), kin(g), g.t, true, stage(g));
  beside_him(c, g, in, px - 44, py + 2);
  if (g.asleep) for (int i = 0; i < 2; i++) zed(c, px + 14 + i * 8, py - 34 - i * 8 - int(g.t * 2) % 4);
  falling(c, g, in, -100);
  if (g.heart > 0) heart(c, px, py - 44 - int((1.5f - g.heart) * 8));
  else if (in.mail && g.asleep && in.claude != Claude::Waiting) envelope(c, px - 34, 40);
  else if (in.mail && !ask) { const int my = std::max(14, c.under + 1); bubble(c, px + 18, my, 26, 22); envelope(c, px + 30, my + 11); }
  if (ask) which_way(c, g, o.n);
}

// Long trips: The Alps, Sardinia, Rome and Pisa — day, night, transit, sleep, activities and meals.
static void alps_bg(Canvas &c, const Game &g, bool n, bool dusk) {
  c.rect(0, 0, W, 86, n ? C(0x131b38) : dusk ? C(0xd98a5f) : C(0x7ac3ef));
  if (n) {
    for (int i = 0; i < 28; i++) c.rect((i * 53 + 11) % W, (i * 23 + 5) % 58, 1, 1, WHITE);
    c.oval(196, 22, 8, 8, C(0xfff1b8)); c.oval(199, 20, 7, 7, C(0x131b38));
  } else {
    c.oval(42, 24, 9, 9, YELLOW);
  }
  // Distant snow peaks + iconic Matterhorn pyramid
  for (int i = 0; i < 52; i++) {
    const int w = i * 9 / 10 + 1;
    c.rect(142 - w, 24 + i, w * 2 + 1, 1, i < 20 ? (n ? C(0x9fb2d4) : WHITE) : (n ? C(0x3a4a70) : C(0x7d92b8)));
    if (i >= 18) c.rect(142, 24 + i, w, 1, n ? C(0x283658) : C(0x5c729c));  // shadow facet
  }
  for (int i = 0; i < 36; i++) {
    c.rect(52 - i, 44 + i, i * 2 + 1, 1, i < 12 ? (n ? C(0x9fb2d4) : WHITE) : (n ? C(0x465880) : C(0x93aac9)));
    c.rect(206 - i, 48 + i, i * 2 + 1, 1, i < 12 ? (n ? C(0x9fb2d4) : WHITE) : (n ? C(0x3d4d74) : C(0x889ec0)));
  }
  // Snow slopes
  c.rect(0, 80, W, H - 80, n ? C(0x8fa3c4) : C(0xf0f6fc));
  c.oval(60, 86, 95, 16, n ? C(0x9cb0d1) : WHITE);
  c.oval(190, 90, 85, 18, n ? C(0x8498ba) : C(0xe2eef8));
  // Alpine pines
  for (int px : {20, 44, 214}) {
    c.rect(px - 1, 80, 3, 9, n ? C(0x2d2018) : WOOD);
    for (int t = 0; t < 3; t++)
      for (int i = 0; i < 9; i++) c.rect(px - i, 60 + t * 7 + i, i * 2 + 1, 1, n ? C(0x16332c) : C(0x246b47));
  }
  // Warm wooden chalet on the right
  c.rect(166, 68, 30, 18, n ? C(0x4a301e) : C(0x8f5932));
  for (int i = 0; i < 10; i++) c.rect(163 + i, 67 - i, 36 - i * 2, 1, n ? C(0x9fb2d4) : WHITE);
  c.rect(173, 73, 6, 6, n ? YELLOW : C(0xffe17d));  // glowing window
  c.rect(184, 73, 6, 6, n ? YELLOW : C(0xffe17d));
  for (int i = 0; i < 3; i++) c.oval(190 + int(3 * std::sin(g.t * 2 + i)), 54 - i * 5, 2 + i, 2, n ? C(0x637396) : WHITE);
}

static void sardinia_bg(Canvas &c, const Game &g, bool n, bool dusk) {
  c.rect(0, 0, W, 68, n ? C(0x101836) : dusk ? C(0xe08758) : C(0x6ec7f2));
  if (n) {
    for (int i = 0; i < 28; i++) c.rect((i * 47 + 7) % W, (i * 19 + 4) % 52, 1, 1, WHITE);
    c.oval(194, 20, 8, 8, C(0xfff1b8));
  } else {
    c.oval(192, 24, 10, 10, YELLOW);
  }
  // Turquoise sea
  c.rect(0, 68, W, 32, n ? C(0x12325c) : C(0x1fb2c9));
  for (int i = 0; i < 22; i++)
    c.rect(((i * 39 + int(g.t * 8)) % 250) - 6, 72 + (i * 13) % 24, 8, 1, n ? C(0x3a649c) : C(0x9cf0f8));
  // Limestone sea caves & cliffs on the right
  c.oval(206, 68, 44, 26, n ? C(0x4b4a5e) : C(0xd9cdb2));
  c.oval(184, 74, 20, 16, n ? C(0x3d3c4f) : C(0xc4b698));
  c.oval(204, 75, 11, 11, n ? C(0x0b1730) : C(0x164a66));  // dark sea cave arch
  c.rect(193, 75, 22, 8, n ? C(0x0b1730) : C(0x164a66));
  // Golden sandy beach
  c.rect(0, 96, W, H - 96, n ? C(0x6e5e44) : C(0xf5dc96));
  c.oval(90, 98, 120, 10, n ? C(0x7c6a4d) : C(0xfae6aa));
  // Beach umbrella on the left
  c.rect(34, 74, 2, 28, WHITE);
  c.oval(35, 73, 18, 6, n ? C(0x7c2d3b) : RED);
  c.oval(35, 73, 8, 6, n ? C(0x9fb0c8) : WHITE);
}

static void italy_bg(Canvas &c, const Game &g, bool n, bool dusk) {
  (void)g;
  c.rect(0, 0, W, 86, n ? C(0x161a38) : dusk ? C(0xe08052) : C(0x7bc7f5));
  if (n) {
    for (int i = 0; i < 24; i++) c.rect((i * 61 + 5) % W, (i * 23 + 3) % 52, 1, 1, WHITE);
    c.oval(122, 20, 7, 7, C(0xfff1b8));
  } else {
    c.oval(120, 22, 9, 9, YELLOW);
  }
  // Colosseum on the left
  const uint16_t stone = n ? C(0x5c4f44) : C(0xdeba8c), arch = n ? C(0x282330) : C(0x6e533c);
  c.rect(12, 46, 78, 42, stone);
  c.rect(58, 38, 32, 10, stone);  // taller wall section
  for (int row = 0; row < 2; row++)
    for (int k = 0; k < 6; k++) c.rect(17 + k * 12, 52 + row * 16, 7, 11, n && k % 2 ? C(0xa37c36) : arch);
  // Leaning Tower of Pisa on the right (tilted!)
  const uint16_t marble = n ? C(0x7a7e94) : C(0xf0ece0), trim = n ? C(0x4c5169) : C(0xc2bba8);
  for (int i = 0; i < 56; i++) {
    const int lean = i / 8;  // leans right
    c.rect(176 + lean, 88 - i, 20, 1, i % 9 == 0 ? trim : marble);
  }
  c.rect(185, 25, 14, 7, marble);  // belfry
  // Cobblestone piazza
  c.rect(0, 88, W, H - 88, n ? C(0x3a374a) : C(0xc7b299));
  for (int i = 0; i < 18; i++) c.rect((i * 29) % W, 94 + (i * 11) % 36, 10, 3, n ? C(0x4b475e) : C(0xb39d84));
}

static void transit_view(Canvas &c, const Game &g, bool n, int place) {
  // Cozy cabin interior with large window
  c.rect(0, 0, W, H, n ? C(0x222742) : C(0x4f5b82));
  c.rect(24, 16, 192, 74, n ? C(0x161b33) : C(0x88ccf2));  // window pane
  const Canvas was = c;
  c.x0 = 24; c.x1 = 216; c.y0 = 16; c.y1 = 90;
  const int scroll = int(g.t * 28) % 240;
  if (place == 0) {  // Alps peaks passing
    for (int k = 0; k < 4; k++) {
      const int mx = 24 + ((k * 70 - scroll + 280) % 240);
      for (int i = 0; i < 34; i++) c.rect(mx - i, 56 + i, i * 2 + 1, 1, i < 11 ? WHITE : C(0x6e85ad));
    }
  } else if (place == 1) {  // Sardinia sea passing
    c.rect(24, 58, 192, 32, n ? C(0x12325c) : C(0x1fb2c9));
    for (int k = 0; k < 8; k++) c.rect(24 + ((k * 31 - scroll + 240) % 184), 66 + (k * 7) % 18, 10, 1, WHITE);
  } else {  // Italian hills passing
    for (int k = 0; k < 4; k++) c.oval(24 + ((k * 65 - scroll + 260) % 240), 90, 42, 22, n ? C(0x274238) : C(0x66a352));
  }
  c = was;
  // Window frame
  c.rect(20, 12, 200, 5, C(0x303857)); c.rect(20, 88, 200, 6, C(0x303857));
  c.rect(20, 12, 5, 82, C(0x303857)); c.rect(215, 12, 5, 82, C(0x303857));
  // Seat & pet looking out
  c.rect(68, 94, 104, 41, n ? C(0x472838) : C(0x9e3b4f));
  creature(c, kin(g), 120, 96, false, false, false, g.t, 1, Face::Smile, stage(g));
  dress(c, kin(g), 120, 96, stage(g), false, g.form);
}

static void hotel_sleep(Canvas &c, const Game &g, int place) {
  c.rect(0, 0, W, H, place == 0 ? C(0x302218) : place == 1 ? C(0x222c42) : C(0x2e2638));
  c.rect(144, 18, 54, 42, C(0x111833));  // starry night window
  for (int i = 0; i < 8; i++) c.rect(150 + (i * 17) % 42, 22 + (i * 11) % 30, 1, 1, WHITE);
  c.oval(182, 30, 5, 5, C(0xfff1b8));
  c.rect(142, 16, 58, 2, WOOD); c.rect(142, 60, 58, 2, WOOD);
  c.rect(142, 16, 2, 46, WOOD); c.rect(198, 16, 2, 46, WOOD);
  // Cozy bed
  c.rect(46, 94, 118, 26, WOOD);
  c.rect(50, 86, 110, 14, place == 0 ? RED : place == 1 ? C(0x2e8bc0) : C(0xc96c3b));
  c.oval(68, 86, 14, 6, WHITE);  // pillow
  creature(c, kin(g), 94, 84, true, false, false, g.t, 1, Face::Normal, stage(g));
  for (int i = 0; i < 2; i++) zed(c, 114 + i * 9, 64 - i * 8 - int(g.t * 2) % 4);
}

static void choice_cards(Canvas &c, const Game &g, bool n) {
  for (int i : {0, 1}) {
    const int y = i ? 98 : 6, tip = i ? 127 : 8;
    c.rect(176, y, 56, 30, NAVY);
    c.rect(174, y + 2, 60, 26, NAVY);
    c.rect(194, y + 3, 36, 24, n ? C(0x3b477d) : C(0x8fd3f4));
    if (i == 0) { c.oval(212, y + 15, 7, 7, YELLOW); }
    else { c.rect(206, y + 9, 12, 12, C(0xff8fab)); }
    const int nudge = int(g.t * 2) % 2;
    for (int k = 0; k < 5; k++) c.rect(184 - k, i ? tip - 4 - k - nudge : tip + 4 + k + nudge, k * 2 + 1, 1, YELLOW);
  }
}

void holiday(Canvas &c, const Game &g, const Input &in) {
  const journey::Moment m = journey::now(g);
  const int pl = g.journey.place;
  const bool n = m.night, dusk = m.hour == 19 || m.hour == 20 || m.hour == 7;
  if (m.kind == journey::Transit) {
    transit_view(c, g, n, pl);
  } else if (m.kind == journey::Sleep) {
    hotel_sleep(c, g, pl);
  } else {
    if (pl == 0) alps_bg(c, g, n, dusk);
    else if (pl == 1) sardinia_bg(c, g, n, dusk);
    else italy_bg(c, g, n, dusk);

    const int bob = std::lround(2 * std::sin(g.t * 3.f));
    const int px = 114, py = m.kind == journey::Activity && pl == 1 && m.thing <= 1 ? 88 + bob : 104;
    const bool asleep = m.kind == journey::Nap;
    const Face face = g.heart > 0 || g.smile > 0 || m.kind == journey::Activity ? Face::Smile : Face::Normal;
    if (g.journey.with_family && g.l.sweet != NOBODY)
      mate(c, g, px - 34, py, asleep, false, 1, face);
    creature(c, kin(g), px, py, asleep, m.kind == journey::Activity && !asleep, g.talk > 0, g.t, 0, face, stage(g));
    dress(c, kin(g), px, py, stage(g), false, g.form);
    wear_all(c, g, px, py, false);

    // Activity / meal props
    if (m.kind == journey::Lunch || m.kind == journey::Dinner || m.kind == journey::Breakfast) {
      c.rect(px + 20, py - 2, 26, 12, WOOD);
      c.rect(px + 18, py - 4, 30, 3, pl == 2 ? RED : WHITE);
      c.oval(px + 33, py - 7, 6, 3, pl == 0 ? YELLOW : pl == 1 ? C(0x55c4e8) : C(0xff9a35));  // dish
    } else if (m.kind == journey::Activity) {
      if (pl == 0 && m.thing == 0) { c.rect(px - 18, py + 11, 36, 2, RED); }  // skis
      else if (pl == 0 && m.thing == 1) { c.rect(px - 16, py + 9, 32, 4, C(0xb5452f)); }  // sledge
      else if (pl == 0 && m.thing == 2) {  // snowman
        c.oval(px + 32, py + 4, 9, 9, WHITE); c.oval(px + 32, py - 7, 6, 6, WHITE);
        c.rect(px + 34, py - 8, 5, 2, C(0xff8020));
      } else if (pl == 0 && m.thing == 3) {  // sauna / cocoa steam
        for (int i = 0; i < 3; i++) c.oval(px + 24 + i * 6, py - 12 - int(std::fmod(g.t * 14 + i * 7, 16.f)), 3, 2, WHITE);
      } else if (pl == 1 && m.thing == 2) {  // sandcastle
        c.rect(px + 24, py - 2, 18, 12, C(0xe0bd70)); c.rect(px + 26, py - 6, 5, 4, C(0xe0bd70)); c.rect(px + 35, py - 6, 5, 4, C(0xe0bd70));
        c.rect(px + 32, py - 12, 1, 10, WOOD); c.rect(px + 33, py - 12, 5, 3, RED);
      } else if (pl == 2 && m.thing == 2) {  // sketch easel
        c.rect(px + 26, py - 12, 14, 12, WHITE); c.rect(px + 28, py - 10, 10, 8, C(0x8fd3f4));
        c.rect(px + 28, py, 2, 10, WOOD); c.rect(px + 36, py, 2, 10, WOOD);
      } else if (pl == 2 && m.thing == 3) {  // coin toss at fountain
        c.oval(px + 34, py + 4, 14, 6, C(0x88ccf2));
        c.oval(px + 26, py - 12 - int(std::fabs(std::sin(g.t * 4)) * 12), 2, 2, YELLOW);
      }
    }
    if (asleep) for (int i = 0; i < 2; i++) zed(c, px + 14 + i * 8, py - 18 - i * 8 - int(g.t * 2) % 4);
    beside_him(c, g, in, px + 36, py + 8);
  }
  if (g.snap > 0) { c.rect(0, 0, W, 4, WHITE); c.rect(0, H - 4, W, 4, WHITE); c.rect(0, 0, 4, H, WHITE); c.rect(W - 4, 0, 4, H, WHITE); }
  if (g.heart > 0) heart(c, 114, 58 - int((1.5f - g.heart) * 8));
  if (g.emote_t > 0 && !n) says(c, g, 114, 48);
  if (journey::asking_choice(g)) choice_cards(c, g, n);
}
}  // namespace draw
