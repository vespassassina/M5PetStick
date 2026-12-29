#include "game.h"
#include "qr.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {
constexpr uint16_t C(uint32_t h) {
  return ((h >> 8) & 0xF800) | ((h >> 5) & 0x07E0) | ((h >> 3) & 0x001F);
}
struct Canvas {
  uint16_t *fb;
  int zoom = 1, ox = 0, oy = 0;  // bigger around one point
  void rect(int x, int y, int w, int h, uint16_t c) {
    if (zoom > 1) { x = ox + (x - ox) * zoom; y = oy + (y - oy) * zoom; w *= zoom; h *= zoom; }
    for (int j = std::max(0, y); j < std::min(H, y + h); j++)
      for (int i = std::max(0, x); i < std::min(W, x + w); i++) fb[j * W + i] = c;
  }
  void oval(int cx, int cy, int rx, int ry, uint16_t c) {
    for (int y = -ry; y <= ry; y++) {
      int w = std::lround(rx * std::sqrt(1.f - float(y * y) / (ry * ry)));
      rect(cx - w, cy + y, w * 2 + 1, 1, c);
    }
  }
};

struct Look { uint16_t body, belly, mark, shell, spot; };
constexpr Look LOOKS[3] = {
    {C(0xfff1dc), C(0xfffaf0), C(0x69b84a), C(0xfff1dc), C(0x69b84a)},  // Pip
    {C(0xf2822e), C(0xffe0b0), C(0x8a3410), C(0xffc07a), C(0xd9531e)},  // Ember
    {C(0x55c4e8), C(0xc8f0ff), C(0xff6fa8), C(0xbfeaff), C(0x2a8fd6)},  // Bubble
};
constexpr uint16_t INK = C(0x222222), BLUSH = C(0xf5a3a3), WHITE = C(0xffffff), RED = C(0xe8483b), YELLOW = C(0xffd93b), NAVY = C(0x222b52);

enum class Face { Normal, Smile, Back, Yawn, No };

void creature(Canvas &c, int sp, int x, int y, bool asleep, bool moving, bool eating, float t, int dir,
              Face face = Face::Normal) {
  const Look &l = LOOKS[sp];
  if (face == Face::No) dir = int(t * 6) % 2 ? 3 : -3;
  int step = moving ? int(t * 8) % 2 : 0;
  c.rect(x - 8, y + 9 + step, 5, 3, l.mark);
  c.rect(x + 4, y + 10 - step, 5, 3, l.mark);
  y -= step;
  if (sp == 1)  // Ember: ears and tail
    for (int s : {-1, 1})
      for (int i = 0; i < 7; i++) c.rect(x + s * 8 - i / 2, y - 16 + i, i + 1, 1, i < 3 ? l.mark : l.body);
  if (sp == 1) {
    const int side = dir > 0 ? 1 : dir < 0 ? -1 : 0;
    c.oval(x - side * 15, y + 2, 6, 4, l.body);
    c.oval(x - side * 19, y, 3, 2, l.belly);
  }
  if (sp == 2)  // Bubble: antennae
    for (int s : {-1, 1}) {
      c.rect(x + s * 6, y - 17, 1, 8, l.body);
      c.oval(x + s * 6, y - 18, 2, 2, l.mark);
    }
  c.oval(x, y, sp == 2 ? 14 : 12, asleep ? 9 : (sp == 2 ? 10 : 11), l.body);
  if (face != Face::Back) c.oval(x, y + 4, 7, 5, l.belly);
  else if (sp == 1) { c.oval(x + 3, y + 5, 6, 4, l.mark); c.oval(x + 7, y + 3, 3, 2, l.belly); }  // tail
  if (sp == 0) {  // Pip: sprout
    c.rect(x, y - 16, 2, 6, C(0x3f8f34));
    c.oval(x - 3, y - 16, 3, 2, l.mark);
    c.oval(x + 4, y - 17, 3, 2, l.mark);
  }
  bool blink = std::fmod(t + 2, 4.f) < .15f;
  if (face == Face::Back) return;
  if (asleep) {
    if (face == Face::Smile) {
      c.rect(x - 2, y + 2, 5, 1, INK);
      c.rect(x - 3, y + 1, 1, 1, INK);
      c.rect(x + 3, y + 1, 1, 1, INK);
      c.rect(x - 10, y + 1, 3, 2, BLUSH);
      c.rect(x + 8, y + 1, 3, 2, BLUSH);
    }
    c.rect(x - 7, y - 1, 5, 1, INK);
    c.rect(x + 3, y - 1, 5, 1, INK);
  } else if (face == Face::Yawn) {
    c.rect(x - 7, y - 3, 4, 1, INK);
    c.rect(x + 4, y - 3, 4, 1, INK);
    c.oval(x, y + 3, 3, 4, INK);
    c.rect(x - 1, y + 5, 3, 2, BLUSH);
  } else {
    for (int ex : {x - 6 + dir, x + 4 + dir}) {
      c.rect(ex, y - 4, 3, blink ? 1 : 4, INK);
      if (!blink) c.rect(ex, y - 4, 1, 1, WHITE);
    }
    c.rect(x - 10, y + 1, 3, 2, BLUSH);
    c.rect(x + 8, y + 1, 3, 2, BLUSH);
    c.rect(x - 1, y + 2, 3, eating && int(t * 8) % 2 ? 4 : 1, INK);
  }
}

void egg(Canvas &c, int sp, int x, int y, int r) {
  const Look &l = LOOKS[sp];
  for (int j = -r; j <= r; j++) {  // narrower on top
    float k = std::sqrt(std::max(0.f, 1.f - float(j * j) / (r * r)));
    int w = std::lround(k * r * (j < 0 ? .72f + .06f * j / r : .78f));
    c.rect(x - w, y + j, w * 2 + 1, 1, l.shell);
  }
  c.oval(x - r / 4, y - r / 3, r / 6, r / 7, l.spot);
  c.oval(x + r / 3, y + r / 8, r / 5, r / 6, l.spot);
  c.oval(x - r / 5, y + r / 2, r / 7, r / 8, l.spot);
}

void zed(Canvas &c, int x, int y) {
  c.rect(x, y, 5, 1, WHITE);
  for (int i = 0; i < 3; i++) c.rect(x + 3 - i, y + 1 + i, 1, 1, WHITE);
  c.rect(x, y + 4, 5, 1, WHITE);
}

void heart(Canvas &c, int x, int y) {
  c.oval(x - 3, y, 3, 3, RED);
  c.oval(x + 3, y, 3, 3, RED);
  for (int i = 0; i < 6; i++) c.rect(x - 5 + i, y + 2 + i, 11 - 2 * i, 1, RED);
}

void tree(Canvas &c, int x, bool n) {
  c.rect(x - 4, 68, 8, 36, n ? C(0x3d2a1c) : C(0x8a5a32));
  uint16_t leaf = n ? C(0x173d29) : C(0x2f8f4a);
  c.oval(x, 56, 19, 16, leaf);
  c.oval(x - 14, 68, 12, 10, leaf);
  c.oval(x + 15, 67, 13, 11, leaf);
  for (int k : {-9, 8, -2}) c.oval(x + k, k == -2 ? 49 : 63 + k / 3, 2, 2, n ? C(0x7a2a2a) : RED);
}

void palm(Canvas &c, int x, bool n) {
  for (int i = 0; i < 46; i++) c.rect(x + i * i / 260, 104 - i, 5, 1, n ? C(0x3d2a1c) : C(0xa9783f));
  uint16_t leaf = n ? C(0x1b4a30) : C(0x3fae55);
  for (int s : {-1, 1}) {
    c.oval(x + 8 + s * 13, 58, 14, 4, leaf);
    c.oval(x + 8 + s * 9, 66, 9, 3, leaf);
  }
  c.oval(x + 9, 54, 5, 6, leaf);
}

void apple(Canvas &c, int x, int y) {
  c.oval(x, y, 4, 4, RED);
  c.rect(x, y - 6, 1, 3, C(0x3f8f34));
}
void hand(Canvas &c, int x, int y) {
  for (int i = 0; i < 4; i++) c.rect(x - 5 + i * 3, y - 6 + (i == 0 || i == 3), 2, 7, C(0xffd9b0));
  c.rect(x - 5, y, 11, 6, C(0xffd9b0));
  c.rect(x + 6, y + 1, 2, 3, C(0xffd9b0));
}
void ball(Canvas &c, int x, int y) {
  c.oval(x, y, 5, 5, YELLOW);
  c.rect(x - 5, y - 1, 11, 2, RED);
}
void moon(Canvas &c, int x, int y, uint16_t around) {
  c.oval(x, y, 6, 6, C(0x6d7fd0));
  c.oval(x + 3, y - 2, 5, 5, around);
}
void bubble(Canvas &c, int x, int y, int w, int h) {
  c.rect(x + 2, y, w - 4, h, WHITE);
  c.rect(x, y + 2, w, h - 4, WHITE);
  c.rect(x + 1, y + 1, w - 2, h - 2, WHITE);
  c.oval(x - 1, y + h + 2, 2, 2, WHITE);
  c.oval(x - 5, y + h + 7, 1, 1, WHITE);
}
void digit(Canvas &c, int n, int x, int y, int s, uint16_t col) {  // 3x5, s pixels a dot
  static const uint16_t F[10] = {0x7b6f, 0x2c97, 0x73e7, 0x73cf, 0x5bc9, 0x79cf, 0x79ef, 0x7249, 0x7bef, 0x7bcf};
  for (int i = 0; i < 15; i++)
    if (F[n] >> (14 - i) & 1) c.rect(x + i % 3 * s, y + i / 3 * s, s, s, col);
}
void number(Canvas &c, int v, int digits, int x, int y, int s, uint16_t col) {
  for (int i = digits - 1; i >= 0; i--, v /= 10) digit(c, v % 10, x + i * 4 * s, y, s, col);
}

void clock_face(Canvas &c, const Game &g) {
  const Clock &k = g.clock;
  auto col = [&](int f) { return f == g.field ? YELLOW : C(0x8f9bd0); };
  number(c, k.h, 2, 48, 26, 8, col(0));
  number(c, k.mi, 2, 136, 26, 8, col(1));
  c.rect(116, 38, 8, 6, C(0x8f9bd0));
  c.rect(116, 52, 8, 6, C(0x8f9bd0));
  number(c, k.d, 2, 48, 88, 4, col(2));
  number(c, k.mo, 2, 88, 88, 4, col(3));
  number(c, k.y, 4, 128, 88, 4, col(4));
  static const int X[5][2] = {{48, 56}, {136, 56}, {48, 28}, {88, 28}, {128, 60}};
  c.rect(X[g.field][0], g.field < 2 ? 72 : 114, X[g.field][1], 3, YELLOW);
}

void setup_face(Canvas &c, const Game &g, const Input &in) {  // scan it, or type the digits
  for (int r : {15, 10, 5}) {  // Wi-Fi
    for (int i = -r; i <= r; i++) {
      const int y = 24 - std::lround(std::sqrt(float(r * r - i * i)));
      if (std::abs(i) * 4 <= r * 3) c.rect(52 + i, y, 2, 3, WHITE);
    }
  }
  c.oval(52, 24, 2, 2, WHITE);
  number(c, in.code / 10000, 4, 14, 38, 5, YELLOW);
  number(c, in.code % 10000, 4, 14, 70, 5, YELLOW);
  const bool ok = in.link == Link::Ok, bad = in.link == Link::Bad;
  const int hop = ok ? std::abs(int(5 * std::sin(g.t * 9))) : 0;
  creature(c, g.species, 40, 118 - hop, false, in.link == Link::Busy, false, g.t, bad ? 0 : 1, bad ? Face::No : Face::Normal);
  if (ok) for (int i = 0; i < 12; i++) c.rect(70 + i, i < 4 ? 116 + i : 123 - i, 3, 3, C(0x69d84a));
  if (bad) for (int i = 0; i < 10; i++) { c.rect(70 + i, 110 + i, 3, 3, RED); c.rect(79 - i, 110 + i, 3, 3, RED); }
  if (in.link == Link::Busy) for (int i = 0; i < 3; i++) if (int(g.t * 3) % 4 > i) c.rect(68 + i * 7, 116, 3, 3, WHITE);
  c.rect(W - H, 0, H, H, WHITE);
  for (int i = 0; in.qr && i < QR * QR; i++)
    if (in.qr[i]) c.rect(W - H + 10 + i % QR * 4, 10 + i / QR * 4, 4, 4, 0);
}

void sky(Canvas &c, const Game &g, const Input &in, int cam, bool n, bool dusk) {
  const bool grey = in.sky >= Sky::Overcast;
  const uint16_t air = n ? (grey ? C(0x20263c) : C(0x141a3a)) : grey ? C(0x93a4b5) : dusk ? C(0xf7a072) : C(0x8fd3f4);
  c.rect(0, 0, W, 74, air);
  if (dusk && !grey) c.rect(0, 48, W, 26, C(0xffc98a));
  if (n && !grey) {
    c.oval(202, 20, 9, 9, C(0xf4f1d0));
    c.oval(198, 17, 8, 8, air);
    for (int i = 0; i < 30; i++) c.rect((i * 67) % 236, (i * 23) % 61, 1, 1, C(0xcfd6ff));
  } else if (!grey) {
    c.oval(202, dusk ? 58 : 20, 10, 10, dusk ? C(0xfff0b0) : YELLOW);
  }
  const int clouds = in.sky == Sky::Clear ? (n ? 0 : 3) : in.sky == Sky::Clouds ? 6 : 9;
  const uint16_t puff = n ? C(0x39415e) : grey ? C(0xb9c5d1) : dusk ? C(0xffe3cf) : WHITE;
  for (int i = 0; i < clouds; i++) {
    int cx = int(i * 330 / clouds + g.t * 3 - cam / 4) % 330;
    cx = (cx + 330) % 330 - 40;
    c.oval(cx, 14 + i * 11 % 24, grey ? 26 : 14, grey ? 8 : 5, puff);
    c.oval(cx + 9, 10 + i * 11 % 24, grey ? 15 : 8, grey ? 7 : 5, puff);
  }
  if (in.sky == Sky::Storm && std::fmod(g.t, 9.f) < .15f) c.rect(0, 0, W, 74, n ? C(0x4a5480) : C(0xc3cedc));
}

void falling(Canvas &c, const Game &g, const Input &in, int px) {  // rain, snow, fog, in front of all
  if (in.sky == Sky::Rain || in.sky == Sky::Storm)
    for (int i = 0; i < 70; i++) {
      const int x = (i * 53) % W, y = (i * 37 + int(g.t * 170)) % H;
      if (g.asleep || std::abs(x - px - 4) > 25 || y < 74) c.rect(x, y, 1, 5, C(0xd6e6f5));
    }
  if (in.sky == Sky::Snow)
    for (int i = 0; i < 60; i++)
      c.rect((i * 53 + int(4 * std::sin(g.t + i)) + W) % W, (i * 37 + int(g.t * (18 + i % 3 * 6))) % H, 2, 2, WHITE);
  if (in.sky == Sky::Fog)
    for (int y = 30; y < H; y++)
      for (int x = (y + y / 6 * 3) % 3; x < W; x += y / 6 % 2 ? 3 : 2) c.rect(x, y, 1, 1, C(0xd5dde5));
}

void tool_row(Canvas &c, const Game &g) {
  c.rect(79, 6, 82, 24, NAVY);
  c.rect(77, 8, 86, 20, NAVY);
  const int at = 81 + int(g.tool) * 27;
  c.rect(at, 8, 24, 20, YELLOW);
  c.rect(at + 2, 10, 20, 16, C(0x3b477d));
  apple(c, 93, 19);
  hand(c, 119, 18);
  ball(c, 147, 18);
}

void island(Canvas &c, const Game &g, const Input &in) {
  const int m = in.hour * 60 + in.now.mi;
  const bool n = m < in.rise - 30 || m >= in.set + 30;
  const bool dusk = !n && (m < in.rise + 30 || m >= in.set - 30);
  const bool snow = in.sky == Sky::Snow;
  const int cam = std::clamp(int(g.x) - W / 2, 0, WORLD - W);
  sky(c, g, in, cam, n, dusk);
  c.rect(0, 74, W, H - 74, n ? C(0x10305c) : C(0x2a9fd6));
  for (int i = 0; i < 30; i++)
    c.rect((i * 41 + int(g.t * 6)) % 250 - 8, 78 + (i * 17) % 56, 6, 1, n ? C(0x2b5288) : C(0x7fd0ee));
  auto sx = [&](int wx) { return wx - cam; };
  const uint16_t ground = snow ? (n ? C(0x7c89a8) : C(0xeef4fa)) : n ? C(0x2a5238) : C(0x69b84a);
  const uint16_t blade = n ? C(0x1b3a27) : C(0x3f8f34);
  c.oval(sx(WORLD / 2), 116, WORLD / 2 - 14, 22, n ? C(0x6e6650) : C(0xf2d791));
  c.oval(sx(WORLD / 2), 108, WORLD / 2 - 40, 18, ground);
  c.oval(sx(430), 98, 90, 14, ground);  // hill
  const int tall = std::lround(g.grass * 10);
  for (int i = 0; i < 90; i++) c.rect(sx(70 + (i * 137) % 580), 100 + (i * 7) % 15 - tall, 1, 3 + tall, blade);
  for (int i = 0; i < 24 && !snow; i++) {  // flowers
    int fx = sx(90 + (i * 199) % 540), fy = 102 + (i * 11) % 14;
    c.rect(fx - 1, fy, 3, 1, n ? C(0x8888aa) : (i % 2 ? WHITE : C(0xff8fc0)));
    c.rect(fx, fy - 1, 1, 3, n ? C(0x8888aa) : (i % 2 ? WHITE : C(0xff8fc0)));
  }
  tree(c, sx(130), n);
  tree(c, sx(455), n);
  palm(c, sx(625), n);
  c.oval(sx(548), 108, 26, 8, n ? C(0x1a3f6e) : C(0x55bce8));  // pond
  int hx = sx(270);                                            // hut
  c.rect(hx, 86, 32, 20, n ? C(0x4f3926) : C(0xc58a52));
  for (int i = 0; i < 13; i++) c.rect(hx - 4 + i * 1.5f, 86 - i, 40 - i * 3, 1, n ? C(0x57241c) : C(0xb5452f));
  c.rect(hx + 11, 92, 10, 14, n ? C(0xffcf5a) : C(0x5a3a22));

  for (auto &a : g.apples)
    if (a.on) apple(c, sx(a.x), a.y);
  const int px = sx(g.x);
  int py = 104;
  const Face face = g.sulk > 0 && !g.asleep ? Face::Back
                    : g.refuse > 0          ? Face::No
                    : g.smile > 0           ? Face::Smile
                    : yawning(g, in)        ? Face::Yawn
                                            : Face::Normal;
  if (g.hug > 0 && !g.asleep) {  // it runs up to you
    c.zoom = g.hug > 2.5f ? 1 : 2;
    c.ox = px;
    c.oy = 112;
  }
  c.oval(px, py + 11, 12, 2, blade);
  if ((g.greet > 0 || g.hug > 0) && !g.asleep) py -= std::abs(int(6 * std::sin(g.t * 9)));  // hops
  creature(c, g.species, px, py, g.asleep, g.moving, g.eat > 0, g.t, g.front ? 0 : g.dir, face);
  if (g.hug > 0 && !g.asleep && c.zoom > 1) heart(c, px + 20, py - 18);
  c.zoom = 1;
  if (!g.asleep && (in.sky == Sky::Rain || in.sky == Sky::Storm) && g.hug == 0) {  // a leaf keeps it dry
    c.rect(px + 15, 78, 2, 34, C(0x3f8f34));
    c.oval(px + 4, 76, 24, 6, C(0x4fae4a));
    c.rect(px - 19, 76, 46, 1, C(0x2f8f4a));
  }
  if (g.refuse > 0) apple(c, px + (g.dir > 0 ? 24 : -24), 108);
  if (g.ball.on) ball(c, g.ball.held ? px + g.dir * 14 : sx(g.ball.x), g.ball.held ? py + 4 : int(g.ball.y));
  if (tall)
    for (int i = 0; i < 160; i++) c.rect(sx(60 + (i * 97) % 600), 118 - tall + (i * 5) % 6, 1, tall, blade);
  if (g.asleep)
    for (int i = 0; i < 2; i++) zed(c, px + 14 + i * 8, py - 18 - i * 8 - int(g.t * 2) % 4);
  falling(c, g, in, px);

  if (g.heart > 0) heart(c, px, py - 30 - int((1.5f - g.heart) * 8));
  if (g.greet > 0 && !g.asleep) heart(c, px, 66);
  if (g.sulk > 0 && !g.asleep) {  // a small dark cloud of its own
    c.oval(px, 70, 11, 5, C(0x59627a));
    c.oval(px + 6, 66, 7, 5, C(0x59627a));
  }
  const bool quiet = g.asleep || g.eat > 0 || g.refuse > 0 || g.heart > 0 || g.greet > 0 || g.sulk > 0 || g.hug > 0 || g.ball.on;
  const Want w = want(g);
  if (!quiet && w != Want::None) {
    bubble(c, px + 16, 46, 24, 22);
    const int bx = px + 28, by = 57;
    if (w == Want::Food) apple(c, bx, by + 1);
    if (w == Want::Rest) moon(c, bx, by, WHITE);
    if (w == Want::Play) ball(c, bx, by);
    if (w == Want::Love) heart(c, bx, by - 2);
  }
  if (g.tools > 0) tool_row(c, g);
  if (in.battery < 15) {
    c.rect(6, 6, 16, 9, WHITE);
    c.rect(22, 9, 2, 3, WHITE);
    c.rect(7, 7, 14, 7, NAVY);
    c.rect(8, 8, 3, 5, RED);
  }
}
}  // namespace

void render(const Game &g, const Input &in, uint16_t *fb) {
  Canvas c{fb};
  if (g.screen == Screen::Island) return island(c, g, in);
  c.rect(0, 0, W, H, C(0x141a3a));
  for (int i = 0; i < 40; i++) c.rect((i * 67) % 238, (i * 29) % 90, 1, 1, C(0xcfd6ff));
  if (g.screen == Screen::Clock) return clock_face(c, g);
  if (g.screen == Screen::Setup) return setup_face(c, g, in);
  c.oval(W / 2, 140, 190, 30, C(0x2a5238));
  if (g.screen == Screen::Eggs) {
    for (int i = 0; i < 3; i++) {
      bool sel = i == g.species;
      int x = 45 + i * 75, wobble = sel ? std::lround(2 * std::sin(g.t * 8)) : 0;
      c.oval(x, 108, sel ? 24 : 18, 5, sel ? C(0xffd93b) : C(0x1b3a27));
      egg(c, i, x + wobble, sel ? 72 : 80, sel ? 32 : 25);
    }
    return;
  }
  const int x = W / 2;
  if (g.hatch < 2) {
    int wobble = std::lround((1 + g.hatch * 2) * std::sin(g.t * 20));
    egg(c, g.species, x + wobble, 74, 36);
    for (int i = 0; i < int(g.hatch * 8); i++)  // crack
      c.rect(x + wobble - 24 + i * 4, 70 + (i % 2 ? 5 : -1), 5, 2, INK);
  } else {
    creature(c, g.species, x, 90, false, false, false, g.t, 0);
    c.oval(x - 26, 106, 14, 7, LOOKS[g.species].shell);
    c.oval(x + 27, 107, 13, 6, LOOKS[g.species].shell);
    heart(c, x, 48);
  }
}
