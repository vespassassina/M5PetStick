#include "game.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr uint16_t C(uint32_t h) {
  return ((h >> 8) & 0xF800) | ((h >> 5) & 0x07E0) | ((h >> 3) & 0x001F);
}
struct Canvas {
  uint16_t *fb;
  void rect(int x, int y, int w, int h, uint16_t c) {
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
constexpr uint16_t INK = C(0x222222), BLUSH = C(0xf5a3a3), WHITE = C(0xffffff), RED = C(0xe8483b);

void creature(Canvas &c, int sp, int x, int y, bool asleep, bool moving, bool eating, float t, int dir) {
  const Look &l = LOOKS[sp];
  int step = moving ? int(t * 8) % 2 : 0;
  c.rect(x - 8, y + 9 + step, 5, 3, l.mark);
  c.rect(x + 4, y + 10 - step, 5, 3, l.mark);
  y -= step;
  if (sp == 1)  // Ember: ears and tail
    for (int s : {-1, 1})
      for (int i = 0; i < 7; i++) c.rect(x + s * 8 - i / 2, y - 16 + i, i + 1, 1, i < 3 ? l.mark : l.body);
  if (sp == 1) {
    c.oval(x - dir * 15, y + 2, 6, 4, l.body);
    c.oval(x - dir * 19, y, 3, 2, l.belly);
  }
  if (sp == 2)  // Bubble: antennae
    for (int s : {-1, 1}) {
      c.rect(x + s * 6, y - 17, 1, 8, l.body);
      c.oval(x + s * 6, y - 18, 2, 2, l.mark);
    }
  c.oval(x, y, sp == 2 ? 14 : 12, asleep ? 9 : (sp == 2 ? 10 : 11), l.body);
  c.oval(x, y + 4, 7, 5, l.belly);
  if (sp == 0) {  // Pip: sprout
    c.rect(x, y - 16, 2, 6, C(0x3f8f34));
    c.oval(x - 3, y - 16, 3, 2, l.mark);
    c.oval(x + 4, y - 17, 3, 2, l.mark);
  }
  bool blink = std::fmod(t + 2, 4.f) < .15f;
  if (asleep) {
    c.rect(x - 7, y - 1, 5, 1, INK);
    c.rect(x + 3, y - 1, 5, 1, INK);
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

void island(Canvas &c, const Game &g, const Input &in) {
  const bool n = in.hour >= 19 || in.hour < 7;
  const int cam = std::clamp(int(g.x) - W / 2, 0, WORLD - W);
  c.rect(0, 0, W, 74, n ? C(0x141a3a) : C(0x8fd3f4));
  if (n) {
    c.oval(202, 20, 9, 9, C(0xf4f1d0));
    c.oval(198, 17, 8, 8, C(0x141a3a));
    for (int i = 0; i < 30; i++) c.rect((i * 67) % 236, (i * 29) % 58, 1, 1, C(0xcfd6ff));
  } else {
    c.oval(202, 20, 10, 10, C(0xffd93b));
    for (int i = 0; i < 3; i++) {
      int cx = int(i * 110 + g.t * 3 - cam / 4) % 330;
      cx = (cx + 330) % 330 - 40;
      c.oval(cx, 18 + i * 11 % 24, 14, 5, WHITE);
      c.oval(cx + 9, 14 + i * 11 % 24, 8, 5, WHITE);
    }
  }
  c.rect(0, 74, W, H - 74, n ? C(0x10305c) : C(0x2a9fd6));
  for (int i = 0; i < 30; i++)
    c.rect((i * 41 + int(g.t * 6)) % 250 - 8, 78 + (i * 17) % 56, 6, 1, n ? C(0x2b5288) : C(0x7fd0ee));
  auto sx = [&](int wx) { return wx - cam; };
  c.oval(sx(WORLD / 2), 116, WORLD / 2 - 14, 22, n ? C(0x6e6650) : C(0xf2d791));
  c.oval(sx(WORLD / 2), 108, WORLD / 2 - 40, 18, n ? C(0x2a5238) : C(0x69b84a));
  c.oval(sx(430), 98, 90, 14, n ? C(0x2a5238) : C(0x69b84a));  // hill
  for (int i = 0; i < 90; i++)
    c.rect(sx(70 + (i * 137) % 580), 100 + (i * 7) % 15, 1, 3, n ? C(0x1b3a27) : C(0x3f8f34));
  for (int i = 0; i < 24; i++) {  // flowers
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
    if (a.on) {
      c.oval(sx(a.x), a.y, 4, 4, RED);
      c.rect(sx(a.x), a.y - 6, 1, 3, C(0x3f8f34));
    }
  int px = sx(g.x), py = 104;
  c.oval(px, py + 11, 12, 2, n ? C(0x1b3a27) : C(0x3f8f34));
  creature(c, g.species, px, py, g.asleep, g.moving, g.eat > 0, g.t, g.dir);
  if (g.asleep)
    for (int i = 0; i < 2; i++) zed(c, px + 14 + i * 8, py - 18 - i * 8 - int(g.t * 2) % 4);
  if (g.heart > 0) heart(c, px, py - 30 - int((1.5f - g.heart) * 8));
  // hunger: apples left out of five, top left
  for (int i = 0; i < 5; i++)
    c.oval(9 + i * 11, 9, 4, 4, i < std::lround((100 - g.hunger) / 20) ? RED : (n ? C(0x333a60) : C(0x6fb0d0)));
}
}  // namespace

void render(const Game &g, const Input &in, uint16_t *fb) {
  Canvas c{fb};
  if (g.screen == Screen::Island) return island(c, g, in);
  c.rect(0, 0, W, H, C(0x141a3a));
  for (int i = 0; i < 40; i++) c.rect((i * 67) % 238, (i * 29) % 90, 1, 1, C(0xcfd6ff));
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
