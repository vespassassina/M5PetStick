#include "draw.h"
#include "photo.h"
#include <cmath>
// Small shows: the fight with a fish, and the times he remembers you are there.
namespace draw {
static float rise(float k) { return 4 * k * (1 - k); }  // 0, 1, 0
void puff(Canvas &c, float k, int x, int y, int dir, uint16_t col) {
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

// Time gone in the present show.
static float gone(const Game &g) { return aside_length(g.aside) - g.aside_t; }
int aside_zoom(const Game &g) {  // up to the glass
  const float t = gone(g);
  if (g.aside == Aside::Knock || g.aside == Aside::Breath) return t > .4f && g.aside_t > .4f ? 2 : 1;
  if (g.aside == Aside::Camera) return t > .5f ? 2 : 1;
  if (g.aside == Aside::Selfie) return int(g.t) % 2 ? 3 : 2;
  if (g.aside == Aside::Peek) return t < .3f || g.aside_t < .3f ? 1 : t < .6f || g.aside_t < .6f ? 2 : 3;
  return 1;
}
Show aside(const Game &g) {
  const float t = gone(g);
  Show s;
  s.dir = 0;
  switch (g.aside) {
    case Aside::Wave: s.face = Face::Smile; s.dy = -std::abs(int(5 * std::sin(t * 7))); break;
    case Aside::Knock:
      s.face = t < 3 ? Face::Wow : Face::Smile;
      s.dx = t < 3 ? std::lround(2 * std::sin(t * 3)) : 0;
      break;
    case Aside::Breath: s.face = t < 1.5f ? Face::Wow : t < 3 ? Face::Normal : Face::Smile; s.dir = t > 1.5f && t < 3 ? 3 : 0; break;
    case Aside::Peek:  // is anybody in there
      s.dx = std::lround(9 * std::sin(t * 2.4f));
      s.dir = std::lround(3 * std::sin(t * 2.4f + .5f));
      s.face = t > 3 ? Face::Smile : Face::Wow;
      break;
    case Aside::Butterfly: s.dir = t < 3.6f ? std::lround(3 * std::cos(t * 2.6f)) : 0; s.face = t < 3.6f ? Face::Normal : t < 5 ? Face::Wow : Face::Smile; break;
    case Aside::Sneeze:
      s.face = t < 1.2f ? Face::Yawn : t < 1.5f ? Face::Strain : Face::Dizzy;
      s.dir = g.dir;
      s.dy = t < 1.2f ? -int(t * 3) : 2;
      s.dx = t < 1.2f ? 0 : -g.dir * std::lround(9 * std::min(1.f, g.aside_t / 1.1f));
      break;
    case Aside::Camera: s.face = t > .8f ? Face::Smile : Face::Normal; s.dir = t > .8f ? 0 : 3; break;
    case Aside::Selfie: s.face = Face::Smile; s.dy = -1; break;
    case Aside::Dizzy: s.face = Face::Dizzy; s.dx = std::lround(4 * std::sin(t * 9)); break;
    default: break;
  }
  return s;
}
static void fog(Canvas &c, float k, int x, int y, int step) {  // breath on the glass, every other pixel
  const int rx = std::lround(40 * k), ry = std::lround(26 * k);
  for (int j = -ry; j <= ry; j++)
    for (int i = -rx; i <= rx; i++)
      if ((i + j * step) % 2 == 0 && (step == 1 || (i + j) % 3 == 0) && i * i * ry * ry + j * j * rx * rx <= rx * rx * ry * ry) c.rect(x + i, y + j, 1, 1, WHITE);
}
void aside_props(Canvas &c, const Game &g, int px, int py) {
  const float t = gone(g);
  const uint16_t fur = look(kin(g)).body, dark = look(kin(g)).mark;
  const int zoom = c.zoom;
  switch (g.aside) {
    case Aside::Wave: {
      const int sway = std::lround(3 * std::sin(t * 12));
      c.oval(px + 13, py - 1, 3, 3, fur);
      c.oval(px + 15 + sway / 2, py - 5, 2, 3, fur);
      c.oval(px + 16 + sway, py - 9, 3, 3, fur);
      break;
    }
    case Aside::Knock: {
      if (zoom < 2) break;
      const float k = std::fmod(t, 1.3f);
      const bool hit = t < 3 && k < .75f && int(k / .125f) % 2 == 0;
      const int x = px + 14, y = py - 8;
      c.oval(x, y + 3, hit ? 5 : 4, hit ? 5 : 4, dark);
      c.oval(x, y + 3, hit ? 4 : 3, hit ? 4 : 3, fur);
      if (hit) for (int i = 0; i < 5; i++) {
        const float a = -2.7f + i * .75f;
        for (int r = 8; r < 12; r++) c.rect(x + std::lround(r * std::cos(a)), y + 3 + std::lround(r * std::sin(a)), 1, 1, WHITE);
      }
      break;
    }
    case Aside::Breath: {
      if (t < .7f || zoom < 2) break;
      c.zoom = 1;
      const int x = std::clamp(px + 62, 44, W - 44), y = 52;
      fog(c, std::min(1.f, (t - .7f) / .7f), x, y, g.aside_t < .9f ? 2 : 1);
      static constexpr int WIDE[] = {5, 11, 13, 13, 11, 9, 7, 5, 3, 1};
      const int rows = std::clamp(int((t - 1.6f) / 1.3f * 10), 0, 10);
      for (int i = 0; i < rows; i++) {
        if (i == 0) { c.rect(x - 11, y - 11, 8, 2, RED); c.rect(x + 4, y - 11, 8, 2, RED); continue; }
        c.rect(x - WIDE[i] , y - 11 + i * 2, WIDE[i] * 2 + 1, 2, RED);
      }
      c.zoom = zoom;
      if (t > 1.5f && t < 3) c.oval(px + 15, py - 6 + rows / 2, 3, 3, fur);  // his finger
      break;
    }
    case Aside::Butterfly: {
      const float land = std::clamp((t - 2.6f) / 1.f, 0.f, 1.f), off = std::max(0.f, t - 5);
      const int x = px + std::lround((1 - land) * 30 * std::cos(t * 2.6f) + off * 40), y = py - std::lround(1 + (1 - land) * (20 + 8 * std::sin(t * 5)) + off * 45);
      const int open = land == 1 && off == 0 ? 2 + int(t * 3) % 2 : 1 + int(t * 14) % 2 * 2;
      for (int s : {-1, 1}) { c.oval(x + s * (open + 1), y - 2, open, 2, C(0xff8ad0)); c.oval(x + s * open, y + 1, open > 1 ? open - 1 : 1, 1, C(0xb98af0)); }
      c.rect(x, y - 3, 1, 6, INK);
      break;
    }
    case Aside::Sneeze:
      if (t >= 1.2f && t < 1.9f)
        for (int i = 0; i < 9; i++) {
          const float k = (t - 1.2f) / .7f;
          c.rect(px + g.dir * (12 + int(k * (14 + i * 4 % 17))), py + 2 + int(k * ((i * 7) % 15 - 7)), i % 3 ? 2 : 3, 2, i % 2 ? WHITE : C(0xbdeaf7));
        }
      break;
    case Aside::Camera: {  // held out at arm's length, looking back at him
      const int x = px + 15 + std::min(4, int(t * 8)), y = py - 6;
      for (int i = 0; i < 4; i++) c.oval(px + 9 + i * 2, py + 1 - i, 2, 2, fur);
      camera(c, x, y);
      if (std::fabs(t - 1.5f) < .15f) for (int r = 3; r < 12; r++) for (int k = 0; k < 8; k++) c.rect(x + std::lround(r * std::cos(k * .785f)), y + std::lround(r * std::sin(k * .785f)), 1, 1, WHITE);
      break;
    }
    case Aside::Selfie:  // the arm comes towards you
      for (int i = 0; i < 6; i++) c.oval(px + 9 + i * 2, py + 3 + i, 2 + i / 2, 2 + i / 2, i == 5 ? dark : fur);
      break;
    case Aside::Dizzy: stars_round(c, px, py - 16, t); break;
    default: break;
  }
}

// Polaroids
constexpr uint16_t PAPER = C(0xfbf7ec), EDGE = C(0xd8d0bf);
static uint16_t blend(uint16_t a, uint16_t b, float k) {
  const auto m = [&](int s, int bits) { const int x = a >> s & bits, y = b >> s & bits; return uint16_t((x + int((y - x) * k)) << s); };
  return m(11, 31) | m(5, 63) | m(0, 31);
}
void viewfinder(Canvas &c, float t) {
  const int in = 8 + int(std::max(0.f, 1 - (t - AIM) * 5) * 8);
  for (int s : {0, 1}) for (int k : {0, 1}) {
    const int x = s ? W - in : in, y = k ? H - in : in;
    c.rect(s ? x - 16 : x, k ? y - 3 : y, 16, 3, WHITE);
    c.rect(s ? x - 3 : x, k ? y - 16 : y, 3, 16, WHITE);
  }
  c.oval(W / 2, H - in - 3, 3, 3, RED);
}
void print(Canvas &c, const Game &g, const Input &in) {
  if (!in.thumb) return;
  const float t = PRINT - g.print_t, up = std::clamp(t / .7f, 0.f, 1.f), down = std::clamp((t - 3.1f) / .4f, 0.f, 1.f), ink = std::clamp((t - .6f) / 1.6f, 0.f, 1.f);
  const int w = THUMB_W + 12, h = THUMB_H + 22, x = (W - w) / 2, y = std::lround(H - (H - 32) * (1 - (1 - up) * (1 - up)) * (1 - down * down));
  c.rect(x + 3, y + 3, w, h, SOOT);
  c.rect(x, y, w, h, EDGE);
  c.rect(x + 1, y + 1, w - 2, h - 2, PAPER);
  for (int j = 0; j < THUMB_H; j++) for (int i = 0; i < THUMB_W; i++) c.rect(x + 6 + i, y + 6 + j, 1, 1, blend(C(0x4a382c), in.thumb[j * THUMB_W + i], ink));
}
void album(Canvas &c, const Game &g, const Input &in) {
  c.rect(0, 0, W, H, PAPER);
  if (!in.photo || !in.shot) return;
  for (int y = 6; y < 114; y++) for (int x = 6; x < W - 6; x++) c.fb[y * W + x] = in.photo[(y + 8) * W + x];
  const Shot &s = *in.shot;
  if (s.year) {
    number(c, s.year, 4, 8, 120, 2, INK); c.rect(40, 124, 4, 2, INK);
    number(c, s.month, 2, 47, 120, 2, INK); c.rect(63, 124, 4, 2, INK);
    number(c, s.day, 2, 70, 120, 2, INK);
  }
  if (s.who == uint8_t(Snap::Him)) heart(c, W / 2, 125);  // he took it
  const int n = in.photos, k = n - g.page;
  number(c, k, 2, 186, 120, 2, INK); c.rect(202, 124, 4, 2, EDGE); number(c, n, 2, 209, 120, 2, INK);
}
}  // namespace draw
