#include "pack.h"
#include <cstdio>
#include "brain.h"
#include "draw.h"
#include "font.h"
#include "game.h"
#include "feast.h"
#include "qr.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>
#include <cstdlib>

namespace draw {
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

// winter, spring, summer, autumn; by day, by night
constexpr uint16_t GRASS[2][4] = {{C(0xa3b58f), C(0x7fce5c), C(0x69b84a), C(0xb3a24a)}, {C(0x3d4d48), C(0x305c3e), C(0x2a5238), C(0x4a4630)}};
constexpr uint16_t BLADE[2][4] = {{C(0x7d9170), C(0x4fa33c), C(0x3f8f34), C(0x8a7830)}, {C(0x2c3a36), C(0x21442d), C(0x1b3a27), C(0x353222)}};
constexpr uint16_t LEAF[2][4] = {{WHITE, C(0x5fb85a), C(0x2f8f4a), C(0xe08a35)}, {C(0x7c89a8), C(0x24503a), C(0x173d29), C(0x5e3a24)}};

void tree(Canvas &c, int x, bool n, int s, int sway) {
  const uint16_t bark = n ? C(0x3d2a1c) : C(0x8a5a32), leaf = LEAF[n][s];
  c.rect(x - 4, 68, 8, 36, bark);
  if (s == 0) {  // bare, a little snow on top
    for (int k : {-1, 1})
      for (int i = 0; i < 20; i++) {
        c.rect(x + k * i - 1, 74 - i, 3, 3, bark);
        if (i > 5) c.rect(x + k * i - 1, 73 - i, 3, 1, leaf);
        if (i < 13) c.rect(x + k * (8 + i) - 1, 67 - i / 4, 3, 2, bark), c.rect(x + k * (8 + i) - 1, 66 - i / 4, 3, 1, leaf);
      }
    c.rect(x - 2, 48, 4, 22, bark);
    return c.rect(x - 2, 47, 4, 2, leaf);
  }
  c.oval(x + sway, 56, 19, 16, leaf);
  c.oval(x - 14 + sway, 68, 12, 10, leaf);
  c.oval(x + 15 + sway, 67, 13, 11, leaf);
  if (s == 1) {  // blossom
    for (int i = 0; i < 14; i++) c.rect(x + sway - 20 + i * 29 % 42, 46 + i * 17 % 28, 3, 2, n ? C(0x8a6a8c) : C(0xffc4dc));
    return;
  }
  for (int k : {-9, 8, -2}) c.oval(x + k + sway, k == -2 ? 49 : 63 + k / 3, 2, 2, n ? C(0x7a2a2a) : RED);
}

void palm(Canvas &c, int x, bool n, int sway) {
  for (int i = 0; i < 46; i++) c.rect(x + i * i / 260, 104 - i, 5, 1, n ? C(0x3d2a1c) : C(0xa9783f));
  uint16_t leaf = n ? C(0x1b4a30) : C(0x3fae55);
  for (int s : {-1, 1}) {
    c.oval(x + 8 + s * 13 + sway, 58, 14, 4, leaf);
    c.oval(x + 8 + s * 9 + sway, 66, 9, 3, leaf);
  }
  c.oval(x + 9, 54, 5, 6, leaf);
}

void apple(Canvas &c, int x, int y) {
  c.oval(x, y, 4, 4, RED);
  c.rect(x, y - 6, 1, 3, C(0x3f8f34));
}
static void food(Canvas &c, int x, int y, int kind) {  // apple, fish, bread, cake, carrot, cheese
  switch (kind) {
    case 1: return fish(c, x, y, 0, 1);
    case 2:
      c.oval(x, y, 6, 4, C(0xc9863f));
      for (int i = -3; i <= 3; i += 3) c.rect(x + i, y - 3, 1, 3, C(0xf2d39b));
      return;
    case 3:
      c.rect(x - 5, y - 1, 11, 6, C(0xf2d39b));
      c.rect(x - 5, y - 3, 11, 3, C(0xff9fc8));
      c.oval(x, y - 5, 2, 2, RED);
      return;
    case 4:
      for (int i = 0; i < 9; i++) c.rect(x - 3 + i / 3, y - 3 + i, 7 - 2 * (i / 3), 1, C(0xff8a3c));
      c.rect(x - 3, y - 6, 2, 3, C(0x3f8f34)), c.rect(x + 1, y - 6, 2, 3, C(0x3f8f34));
      return;
    case 5:
      for (int i = 0; i < 8; i++) c.rect(x - 6 + i, y + 3 - i, 12 - i, 1, YELLOW);
      c.rect(x - 6, y + 4, 12, 1, C(0xc9863f));
      c.rect(x - 1, y, 2, 2, C(0xc9863f)), c.rect(x + 3, y + 2, 2, 2, C(0xc9863f));
      return;
    default: return apple(c, x, y);
  }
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
static void petting(Canvas &c, int x, int y, int kind) {  // pat, tickle, brush, hug
  switch (kind) {
    case 1:  // a feather
      for (int i = 0; i < 12; i++) c.rect(x - 6 + i, y + 5 - i, 2, 2, PALE), c.rect(x - 6 + i, y + 2 - i + i / 4, 2, 3 + (i % 3 == 0), WHITE);
      return;
    case 2:
      c.rect(x - 6, y - 3, 12, 4, WOOD);
      for (int i = -5; i < 6; i += 2) c.rect(x + i, y + 1, 1, 4, PALE);
      return;
    case 3:  // two arms round
      for (int s : {-1, 1}) {
        c.oval(x + s * 6, y, 2, 5, C(0xffd9b0));
        c.rect(x + (s < 0 ? -5 : 1), y + 3, 5, 3, C(0xffd9b0));
      }
      return heart(c, x, y - 4);
    default: return hand(c, x, y);
  }
}
static void bubble_ring(Canvas &c, int x, int y, int r) {
  for (int i = 0; i < 16; i++) c.rect(x + std::lround(r * std::cos(i * .39f)), y + std::lround(r * std::sin(i * .39f)), 1, 1, C(0xbdf0ff));
  c.rect(x - r / 2, y - r / 2, 2, 1, WHITE);
}
static void balloon(Canvas &c, int x, int y) {
  c.oval(x, y, 6, 7, RED);
  c.rect(x - 3, y - 4, 2, 3, WHITE);
  for (int i = 0; i < 12; i++) c.rect(x + (i / 3) % 2, y + 8 + i, 1, 1, PALE);
}
static void drum(Canvas &c, int x, int y, int beat) {
  c.rect(x - 8, y - 4, 17, 10, RED);
  c.rect(x - 8, y - 6, 17, 3, PALE);
  c.rect(x - 8, y + 5, 17, 2, YELLOW);
  for (int s : {-1, 1})
    for (int i = 0; i < 8; i++) c.rect(x + s * (3 + i), y - 7 - i / (beat == (s > 0) ? 1 : 3), 2, 2, WOOD);
}
static void toy_icon(Canvas &c, int x, int y, int kind) {
  switch (kind) {
    case 1: bubble_ring(c, x - 3, y + 2, 4), bubble_ring(c, x + 4, y - 2, 3); return;
    case 2: c.oval(x, y - 2, 4, 5, RED); c.rect(x, y + 3, 1, 4, PALE); return;
    case 3: return drum(c, x, y + 1, 0);
    default: return ball(c, x, y);
  }
}
void fish(Canvas &c, int x, int y, int kind, int dir) {  // small, striped, big, golden
  static constexpr uint16_t SKIN[4] = {C(0x5fa8dc), C(0xff8a3c), C(0x5c9a72), C(0xffc93b)};
  static constexpr int LONG[4] = {4, 6, 9, 6}, TALL[4] = {2, 3, 5, 4};
  const int l = LONG[kind], h = TALL[kind];
  for (int i = 0; i < h + 1; i++) c.rect(x - dir * (l + i) - (dir > 0), y - i, 2, i * 2 + 1, SKIN[kind]);
  c.oval(x, y, l, h, SKIN[kind]);
  if (kind == 1) for (int k : {-2, 1}) c.rect(x + k, y - 2, 2, 5, WHITE);
  if (kind == 2) c.rect(x - 5, y + 2, 11, 2, C(0xd5e8c8));
  if (kind == 3) c.rect(x - 2, y - 3, 4, 1, WHITE);
  c.rect(x + dir * (l - 2), y - 1, 1 + (kind == 2), 1 + (kind == 2), INK);
}
void sparkle(Canvas &c, int x, int y) {
  c.rect(x - 2, y, 5, 1, YELLOW);
  c.rect(x, y - 2, 1, 5, YELLOW);
}
void moon(Canvas &c, int x, int y, uint16_t around) {
  c.oval(x, y, 6, 6, C(0x6d7fd0));
  c.oval(x + 3, y - 2, 5, 5, around);
}
void keepsake(Canvas &c, Keep k, int x, int y) {  // 11 wide, stands on y
  switch (k) {
    case Keep::Egg:
      c.oval(x, y - 4, 5, 4, C(0xfff1dc));
      for (int i = 0; i < 6; i++) c.rect(x - 5 + i * 2, y - 7 - i % 2 * 2, 2, 3, C(0xfff1dc));
      c.rect(x - 2, y - 3, 2, 2, C(0xe8a070));
      break;
    case Keep::Apple:  // of gold
      c.oval(x, y - 4, 4, 4, C(0xffc93b));
      c.rect(x - 2, y - 6, 2, 2, C(0xfff3b0));
      c.rect(x, y - 10, 1, 3, C(0x3f8f34));
      break;
    case Keep::Ball: ball(c, x, y - 5); break;
    case Keep::Heart: heart(c, x, y - 7); break;
    case Keep::Storm:  // a bolt in a jar
      c.rect(x - 4, y - 10, 9, 10, C(0x33406e));
      c.rect(x - 3, y - 12, 7, 2, C(0xb98a4a));
      for (int i = 0; i < 4; i++) { c.rect(x + 1 - i / 2, y - 9 + i, 2, 1, YELLOW); c.rect(x + 1 - i / 2, y - 5 + i, 2, 1, YELLOW); }
      c.rect(x - 2, y - 6, 5, 1, YELLOW);
      break;
    case Keep::Snow:  // a snow globe
      c.oval(x, y - 7, 5, 5, C(0x9fd8f0));
      c.oval(x, y - 4, 4, 2, WHITE);
      c.rect(x - 1, y - 8, 3, 3, WHITE);
      c.rect(x - 4, y - 2, 9, 2, C(0x8a5a32));
      break;
    case Keep::Star:
      c.rect(x - 1, y - 11, 3, 3, YELLOW);
      c.rect(x - 5, y - 8, 11, 2, YELLOW);
      c.rect(x - 3, y - 6, 7, 3, YELLOW);
      c.rect(x - 4, y - 3, 3, 2, YELLOW);
      c.rect(x + 2, y - 3, 3, 2, YELLOW);
      break;
    case Keep::Photo:  // you two
      c.rect(x - 5, y - 11, 11, 11, C(0xb98a4a));
      c.rect(x - 4, y - 10, 9, 9, C(0xcdeefb));
      c.oval(x - 1, y - 4, 2, 2, C(0xf2822e));
      c.rect(x + 2, y - 7, 2, 2, RED);
      break;
  }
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

void envelope(Canvas &c, int x, int y) {  // 15x11, from its middle
  c.rect(x - 7, y - 5, 15, 11, C(0x9a6a3c));
  c.rect(x - 6, y - 4, 13, 9, C(0xfff1dc));
  for (int i = 0; i < 6; i++) { c.rect(x - 6 + i, y - 4 + i * 4 / 5, 1, 1, C(0x9a6a3c)); c.rect(x + 6 - i, y - 4 + i * 4 / 5, 1, 1, C(0x9a6a3c)); }
  c.rect(x - 1, y - 1, 3, 3, RED);
}
void spark(Canvas &c, int x, int y, int r) {  // Claude
  constexpr uint16_t HOT = C(0xff9a62);
  c.rect(x - r, y, r * 2 + 1, 1, HOT);
  c.rect(x, y - r, 1, r * 2 + 1, HOT);
  c.rect(x - 1, y - 1, 3, 3, HOT);
  if (r > 4) c.rect(x - 2, y - 1, 5, 3, HOT), c.rect(x - 1, y - 2, 3, 5, HOT);
  c.rect(x, y, 1, 1, WHITE);
}
void sign(Canvas &c, int x, int y, bool done) {  // a board on a post that stands on y: it waits for you, or it is done
  c.rect(x - 1, y - 18, 3, 18, WOOD);
  c.rect(x - 12, y - 39, 25, 22, WOOD);
  c.rect(x - 10, y - 37, 21, 18, C(0xfff4dc));
  if (done) {
    for (int i = 0; i < 4; i++) c.rect(x - 6 + i, y - 29 + i, 3, 3, C(0x3f8f34));
    for (int i = 0; i < 7; i++) c.rect(x - 2 + i, y - 26 - i, 3, 3, C(0x3f8f34));
  } else {
    c.rect(x - 1, y - 35, 4, 9, RED);
    c.rect(x - 1, y - 24, 4, 3, RED);
  }
}
void beside_him(Canvas &c, const Game &g, const Input &in, int x, int y) {  // beside him, his feet on y
  if (in.claude == Claude::Waiting || (in.claude == Claude::Done && !g.asleep)) return sign(c, x, y, in.claude == Claude::Done);
  if (g.asleep || g.work || in.claude == Claude::Off) return;
  spark(c, x + std::lround(3 * std::sin(g.t * .9f)), y - 34 + std::lround(3 * std::sin(g.t * 1.7f)), 4 + (std::fmod(g.t, 3.f) < .3f));
}
void laptop(Canvas &c, float t, int x, int y) {  // its back to you
  c.rect(x - 13, y + 1, 27, 13, C(0x8b93a6));
  c.rect(x - 12, y + 2, 25, 11, C(0xc9cfdc));
  c.rect(x - 15, y + 13, 31, 3, C(0x8b93a6));
  spark(c, x, y + 7, 3 + int(t * 2) % 2);
}
void pair_face(Canvas &c, int code) {  // type it on the computer
  c.rect(0, 0, W, H, C(0x141a3a));
  spark(c, W / 2, 30, 9);
  number(c, code / 1000 % 1000, 3, 16, 60, 8, WHITE);
  number(c, code % 1000, 3, 136, 60, 8, WHITE);
}
void text(Canvas &c, const char *s, int x, int y, uint16_t col) {
  for (; *s; s++, x += 12) {
    if (*s < 32 || *s > 126) continue;
    for (int k = 0; k < 5; k++)
      for (int d = 0; d < 8; d++)
        if (FONT[*s - 32][k] >> d & 1) c.rect(x + k * 2, y + d * 2, 2, 2, col);
  }
}
static void small_text(Canvas &c, const char *s, int x, int y, uint16_t col, int max_chars) {
  for (int i = 0; *s && i < max_chars; s++, i++, x += 6) {
    if (*s < 32 || *s > 126) continue;
    for (int k = 0; k < 5; k++)
      for (int d = 0; d < 8; d++)
        if (FONT[*s - 32][k] >> d & 1) c.rect(x + k, y + d, 1, 1, col);
  }
}
void ask_face(Canvas &c, const Game &g, const Input &in) {  // Claude wants a yes or a no
  constexpr int WIDE = 37;
  c.rect(0, 0, W, H, C(0x141a3a));
  spark(c, 16, 15, 8);
  if (g.sent_t > 0) {
    const bool yes = g.decision >= 0;
    spark(c, W / 2, 55, 12);
    text(c, yes ? "allowed" : "denied", W / 2 - (yes ? 42 : 36), 84, yes ? C(0x7fd66a) : RED);
    return;
  }
  if (!in.ask) return;
  char tool[18];
  std::snprintf(tool, sizeof tool, "%.17s", in.ask->tool);
  text(c, tool, 32, 8, WHITE);
  const char *s = in.ask->hint;
  for (int r = 0; r < 6 && *s; r++) {
    int n = int(strlen(s));
    if (n > WIDE) {  // break at a space when there is one near
      n = WIDE;
      while (n > WIDE - 12 && s[n] != ' ') n--;
      if (s[n] != ' ') n = WIDE;
    }
    small_text(c, s, 7, 34 + r * 11, C(0xc9cfdc), n);
    for (s += n; *s == ' '; s++) {}
  }
  if (*s || in.ask->cut) small_text(c, "...", 7, 100, C(0xff9a62), 3);
  small_text(c, "A", 14, 119, WHITE, 1);
  for (int i = 0; i < 4; i++) c.rect(27 + i, 121 + i, 3, 3, C(0x7fd66a));
  for (int i = 0; i < 8; i++) c.rect(31 + i, 124 - i, 3, 3, C(0x7fd66a));
  small_text(c, "B", 196, 119, WHITE, 1);
  for (int i = 0; i < 9; i++) c.rect(209 + i, 117 + i, 3, 3, RED), c.rect(217 - i, 117 + i, 3, 3, RED);
  small_text(c, "C later", 99, 119, C(0x8b93a6), 7);
}
void mail_face(Canvas &c, const Game &g, const Input &in) {
  c.rect(4, 4, W - 8, H - 6, C(0x0c1026));
  c.rect(3, 2, W - 6, H - 6, C(0xfff1dc));
  if (!in.mail) return;
  char row[COLS + 1];
  for (int r = 0; line(in.mail, g.page, r, row); r++) text(c, row, 13, 9 + r * 18, INK);
  const int n = pages(in.mail);
  for (int i = 0; n > 1 && i < n; i++) c.oval(W / 2 - (n - 1) * 5 + i * 10, 122, i == g.page ? 3 : 1, i == g.page ? 3 : 1, i == g.page ? RED : C(0xc9a47c));
}
void robot(Canvas &c, int x, float t, int look, bool talks, bool n, uint16_t shade) {  // StackChan, stands on the ground
  const int y = 87 + (std::fmod(t, 1.2f) < .6f);
  const uint16_t shell = n ? C(0xaeb6cc) : C(0xf4f5f8), edge = n ? C(0x7c86a4) : C(0xb4bccb);
  c.oval(x, 115, 15, 2, shade);
  c.rect(x - 9, 107, 18, 8, edge);  // foot
  c.rect(x - 8, 107, 16, 6, shell);
  c.rect(x - 3, y + 17, 6, 5, C(0x59627a));
  c.rect(x - 15, y - 5, 30, 23, edge);
  c.rect(x - 14, y - 6, 28, 22, shell);
  c.rect(x - 12, y - 4, 24, 18, C(0x10131c));
  const bool shut = std::fmod(t, 3.7f) < .15f;
  for (int s : {-1, 1}) c.rect(x + s * 6 - 1 + look, shut ? y + 3 : y + 1, 3, shut ? 1 : 4, WHITE);
  const int open = talks && int(t * 8) % 2 ? 3 : 1;
  c.rect(x - 3 + look, y + 8, 7, open, WHITE);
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
  creature(c, kin(g), 40, 118 - hop, false, in.link == Link::Busy, false, g.t, bad ? 0 : 1, bad ? Face::No : Face::Normal, me(g));
  if (ok) for (int i = 0; i < 12; i++) c.rect(70 + i, i < 4 ? 116 + i : 123 - i, 3, 3, C(0x69d84a));
  if (bad) for (int i = 0; i < 10; i++) { c.rect(70 + i, 110 + i, 3, 3, RED); c.rect(79 - i, 110 + i, 3, 3, RED); }
  if (in.link == Link::Busy) for (int i = 0; i < 3; i++) if (int(g.t * 3) % 4 > i) c.rect(68 + i * 7, 116, 3, 3, WHITE);
  c.rect(W - H, 0, H, H, WHITE);
  for (int i = 0; in.qr && i < QR * QR; i++)
    if (in.qr[i]) c.rect(W - H + 10 + i % QR * 4, 10 + i / QR * 4, 4, 4, 0);
}

void sky(Canvas &c, const Game &g, const Input &in, int cam, bool n, bool dusk, int sun, int low) {
  const bool grey = in.sky >= Sky::Overcast;
  const uint16_t air = n ? (grey ? C(0x20263c) : C(0x141a3a)) : grey ? C(0x93a4b5) : dusk ? C(0xf7a072) : C(0x8fd3f4);
  c.rect(0, 0, W, 74, air);
  if (dusk && !grey) c.rect(0, low - 26, W, 26, C(0xffc98a));
  if (n && !grey) {
    const uint32_t stars = gene(g, Gene::World);
    for (int i = 0; i < 30; i++) c.rect((i * 67 + (stars ? dice(stars, 20 + i) % 41 : 0)) % 236, (i * 23 + (stars ? dice(stars, 60 + i) % 17 : 0)) % 61, 1, 1, C(0xcfd6ff));
    pasts(c, g, cam);
    const float p = moon_phase(in.now), k = std::cos(p * 6.2832f);
    for (int j = -9; j <= 9; j++) {  // as it is tonight
      const float w = std::sqrt(85.f - j * j);
      int l = std::lround(p < .5f ? w * k : -w), r = std::lround(p < .5f ? w : -w * k);
      if (in.south) { const int was = l; l = -r; r = -was; }
      c.rect(sun - int(w), 20 + j, int(w) * 2 + 1, 1, C(0x262e58));
      if (r > l) c.rect(sun + l, 20 + j, r - l + 1, 1, C(0xf4f1d0));
    }
  } else if (!grey) {
    c.oval(sun, dusk ? low - 16 : 20, 10, 10, dusk ? C(0xfff0b0) : YELLOW);
  }
  const int clouds = in.sky == Sky::Clear ? (n ? 0 : 3) : in.sky == Sky::Clouds ? 6 : 9;
  const uint16_t puff = n ? C(0x39415e) : grey ? C(0xb9c5d1) : dusk ? C(0xffe3cf) : WHITE;
  for (int i = 0; i < clouds; i++) {
    const uint32_t own = gene(g, Gene::World);
    int cx = int(i * 330 / clouds + (own ? dice(own, 100 + i) % 60 : 0) + g.t * (1 + wind(in) * 8) - cam / 4) % 330;
    cx = (cx + 330) % 330 - 40;
    c.oval(cx, 14 + i * 11 % 24, grey ? 26 : 14, grey ? 8 : 5, puff);
    c.oval(cx + 9, 10 + i * 11 % 24, grey ? 15 : 8, grey ? 7 : 5, puff);
  }
  if (in.sky == Sky::Storm && std::fmod(g.t, 9.f) < .15f) c.rect(0, 0, W, 74, n ? C(0x4a5480) : C(0xc3cedc));
}

void falling(Canvas &c, const Game &g, const Input &in, int px, float z) {  // rain, snow, fog, in front of all
  if (in.sky == Sky::Rain || in.sky == Sky::Storm)
    for (int i = 0; i < 70; i++) {
      const int x = (i * 53) % W, y = (i * 37 + int(g.t * 170)) % H;
      if (g.asleep || std::abs(x - px - 4 * z) > 25 * z || y < 112 - 38 * z) c.rect(x, y, 1, 5, C(0xd6e6f5));
    }
  if (in.sky == Sky::Snow)
    for (int i = 0; i < 60; i++)
      c.rect((i * 53 + int(4 * std::sin(g.t + i)) + W) % W, (i * 37 + int(g.t * (18 + i % 3 * 6))) % H, 2, 2, WHITE);
  if (in.sky == Sky::Fog)
    for (int y = 30; y < H; y++)
      for (int x = (y + y / 6 * 3) % 3; x < W; x += y / 6 % 2 ? 3 : 2) c.rect(x, y, 1, 1, C(0xd5dde5));
}

void note(Canvas &c, int x, int y, uint16_t col) {
  c.oval(x - 2, y + 4, 2, 2, col);
  c.rect(x, y - 5, 2, 9, col);
  c.rect(x + 2, y - 5, 4, 2, col);
  c.rect(x + 4, y - 3, 2, 2, col);
}
void cottage(Canvas &c, int x, int y) {
  c.rect(x - 6, y, 13, 7, C(0xf0dcb8));
  for (int i = 0; i < 8; i++) c.rect(x - 8 + i, y - i, 17 - i * 2, 1, C(0xe0553c));
  c.rect(x - 1, y + 2, 4, 5, C(0x5a3a22));
}
void boat(Canvas &c, int x, int y, int half, int dir, int sailor) {  // y is the top of the hull
  static constexpr uint16_t SAIL[3][2] = {{RED, WHITE}, {YELLOW, WHITE}, {C(0x2f8f8a), C(0x27427e)}};
  const int h = half / 4 + 3, mast = x - dir * half / 2;
  c.rect(mast, y - half * 5 / 4, 2, half * 5 / 4, C(0x5a3a22));
  for (int i = 0; i < half; i++) {
    const int w = i * 2 / 3;
    c.rect(dir > 0 ? mast - w : mast + 2, y - half * 5 / 4 + i, w, 1, SAIL[sailor][i / 3 % 2]);
  }
  if (sailor) c.rect(dir > 0 ? mast + 2 : mast - half / 4, y - half * 5 / 4 - 1, half / 4, half / 6, RED);  // a flag
  if (sailor == 2) {  // a star
    const int sx = mast - dir * half / 4, sy = y - half * 5 / 8 + 2, a = half / 8;
    c.rect(sx - a, sy, a * 2 + 1, std::max(1, a / 2), WHITE);
    c.rect(sx, sy - a, std::max(1, a / 2), a * 2 + 1, WHITE);
  }
  for (int i = 0; i < h; i++) c.rect(x - half + i, y + i, (half - i) * 2 + 1, 1, i < 2 ? C(0xb98a4a) : C(0x8a5a32));
}
void place(Canvas &c, int which, int x, int y, int s, bool n, float t) {  // a far shore, s each side, stands on y
  if (s < 2) return;
  auto tint = [&](uint32_t day, uint32_t night) { return n ? C(night) : C(day); };
  auto hump = [&](int hx, int w, int h, uint16_t col) {
    for (int i = 0; i < h; i++) {
      const int r = std::lround(w * std::sqrt(1.f - float(i * i) / (h * h)));
      c.rect(hx - r, y - 1 - i, r * 2 + 1, 1, col);
    }
  };
  if (which == 0) {  // a reef: sand, one palm, coral
    hump(x, s, std::max(1, s / 4), tint(0xf2d791, 0x8f845f));
    c.rect(x - s / 4, y - s, std::max(1, s / 8), s - s / 5, tint(0xa9783f, 0x5a3f28));
    for (int k : {-1, 1}) c.oval(x - s / 4 + k * s / 4, y - s, std::max(1, s / 3), std::max(1, s / 8), tint(0x3fae55, 0x256040));
    for (int k = 0; k < 3; k++) c.rect(x + s / 4 + k * s / 5, y - s / 4 - s * (3 - k) / 8, std::max(1, s / 9), s * (3 - k) / 8, tint(0xff6fa8, 0xa04a78));
  } else if (which == 1) {  // a volcano
    for (int i = 0; i < s; i++) {
      const int r = s - i * 2 / 3;
      c.rect(x - r, y - 1 - i, r * 2 + 1, 1, i > s * 3 / 4 ? C(0xff7a2b) : tint(0x7a4a42, 0x4a2f38));
    }
    for (int i = 0; i < 3; i++) {
      const float k = std::fmod(t * .2f + i / 3.f, 1.f);
      c.oval(x + int(k * s / 2), y - s - int(k * s / 2), 1 + int(k * s / 6), 1 + int(k * s / 7), tint(0xcfc6c6, 0x565a78));
    }
  } else if (which == 2) {  // a jungle
    hump(x, s, s / 2, tint(0x2f8f4a, 0x1d4c34));
    for (int k : {-2, 0, 2}) {
      const int h = s / 2 + (k ? s / 5 : s / 2);
      c.rect(x + k * s / 4, y - h, std::max(1, s / 9), h - s / 4, tint(0x5a3a22, 0x35261c));
      c.oval(x + k * s / 4, y - h, std::max(1, s / 3), std::max(1, s / 5), k ? tint(0x3fae55, 0x256040) : tint(0x69d84a, 0x35804a));
    }
  } else {  // ice
    for (int k : {-1, 1, 0}) {
      const int h = k ? s * 3 / 5 : s;
      for (int i = 0; i < h; i++) {
        const int r = (h - i) * 3 / 5;
        c.rect(x + k * s / 2 - r, y - 1 - i, r, 1, tint(0xffffff, 0xb4c0e0));
        c.rect(x + k * s / 2, y - 1 - i, r + 1, 1, tint(0xa9dcf2, 0x7285b8));
      }
    }
  }
}
void find(Canvas &c, int i, int x, int y) {  // from the sea, up to 13 wide, stands on y
  switch (i) {
    case 0:  // shell
      for (int k = 0; k < 7; k++) c.rect(x - 1 - (6 - k) * 5 / 6, y - 1 - k, 3 + (6 - k) * 5 / 3, 1, C(0xffb3c7));
      for (int k : {-3, 0, 3}) c.rect(x + k, y - 6 + std::abs(k) / 2, 1, 5, C(0xe0708f));
      break;
    case 1:  // starfish
      c.oval(x, y - 5, 3, 3, C(0xff8a3b));
      c.rect(x - 1, y - 11, 3, 5, C(0xff8a3b));
      c.rect(x - 6, y - 7, 13, 3, C(0xff8a3b));
      for (int s : {-1, 1}) c.rect(x + s * 4 - 1, y - 3, 3, 3, C(0xff8a3b));
      c.rect(x, y - 6, 1, 3, C(0xffe0b0));
      break;
    case 2:  // pearl
      c.oval(x, y - 2, 6, 2, C(0x8a78b8));
      c.oval(x, y - 9, 6, 3, C(0xb5a5dc));
      c.oval(x, y - 5, 3, 3, WHITE);
      c.rect(x + 1, y - 4, 2, 2, C(0xd5dcee));
      break;
    case 3:  // crystal
      for (int k = 0; k < 13; k++) {
        const int r = std::min(3, k);
        c.rect(x - r, y - 13 + k, r, 1, C(0xd39bff));
        c.rect(x, y - 13 + k, r + 1, 1, C(0x8d4fe0));
      }
      c.rect(x - 6, y - 5, 3, 5, C(0xd39bff));
      c.rect(x + 4, y - 7, 3, 7, C(0x8d4fe0));
      break;
    case 4:  // lava lamp
      c.rect(x - 3, y - 12, 7, 10, C(0x5a1f4a));
      c.oval(x, y - 9, 2, 2, C(0xff7a2b));
      c.oval(x, y - 4, 2, 1, YELLOW);
      c.rect(x - 4, y - 2, 9, 2, STONE);
      c.rect(x - 2, y - 14, 5, 2, STONE);
      break;
    case 5:  // dragon's egg
      c.oval(x, y - 6, 5, 6, C(0xc93a3a));
      for (int k = 0; k < 5; k++) c.rect(x - 3 + k * 3 % 7, y - 10 + k * 2, 2, 1, C(0xffb03b));
      break;
    case 6:  // mushroom
      c.rect(x - 2, y - 6, 5, 6, C(0xfff1dc));
      c.oval(x, y - 7, 6, 4, RED);
      c.rect(x - 6, y - 6, 13, 3, C(0xfff1dc));
      c.rect(x - 4, y - 9, 2, 2, WHITE);
      c.rect(x + 2, y - 10, 2, 2, WHITE);
      break;
    case 7:  // orchid
      c.rect(x, y - 9, 1, 6, C(0x3f8f34));
      for (int s : {-1, 1}) c.oval(x + s * 3, y - 10, 2, 2, C(0xc55cf0));
      c.oval(x, y - 13, 2, 2, C(0xc55cf0));
      c.rect(x - 1, y - 11, 2, 2, YELLOW);
      c.rect(x - 4, y - 4, 9, 4, C(0xb5652f));
      break;
    case 8:  // totem
      c.rect(x - 4, y - 14, 9, 14, C(0x9a6030));
      c.rect(x - 6, y - 10, 13, 2, C(0x2fb0a0));
      for (int e : {-2, 2}) c.rect(x + e, y - 13, 1, 2, WHITE), c.rect(x + e, y - 6, 1, 2, WHITE);
      c.rect(x - 2, y - 3, 5, 2, RED);
      break;
    case 9:  // ice flower
      c.rect(x, y - 7, 1, 7, C(0x7fb8dc));
      c.rect(x - 5, y - 9, 11, 1, C(0xd8f4ff));
      c.rect(x, y - 14, 1, 11, C(0xd8f4ff));
      for (int k = -3; k <= 3; k++) c.rect(x + k, y - 9 + k, 1, 1, WHITE), c.rect(x + k, y - 9 - k, 1, 1, WHITE);
      break;
    case 10:  // penguin
      c.oval(x, y - 6, 4, 6, C(0x2a3350));
      c.oval(x, y - 5, 2, 4, WHITE);
      for (int e : {-2, 2}) c.rect(x + e, y - 10, 1, 1, WHITE);
      c.rect(x - 1, y - 9, 3, 1, C(0xff9a35));
      c.rect(x - 4, y - 1, 3, 1, C(0xff9a35));
      c.rect(x + 2, y - 1, 3, 1, C(0xff9a35));
      break;
    case 11:  // igloo
      for (int k = 0; k < 7; k++) {
        const int r = std::lround(6 * std::sqrt(1.f - k * k / 49.f));
        c.rect(x - r, y - 1 - k, r * 2 + 1, 1, k % 3 == 2 ? C(0xa9cfe6) : WHITE);
      }
      c.rect(x - 1, y - 4, 4, 4, C(0x33406e));
      break;
  }
}

void tool_icon(Canvas &c, Tool t, int x, int y) {
  if (t == Tool::Apple) apple(c, x, y + 1);
  else if (t == Tool::Hand) hand(c, x, y);
  else ball(c, x + 1, y);
}
void thing_icon(Canvas &c, Tool t, int i, int x, int y) {
  if (t == Tool::Apple) food(c, x, y, i);
  else if (t == Tool::Hand) petting(c, x, y, i);
  else toy_icon(c, x, y, i);
}
void back_arrow(Canvas &c, int x, int y) {
  for (int i = 0; i < 6; i++) c.rect(x - 7 + i, y - i, 1, i * 2 + 1, WHITE);
  c.rect(x - 1, y - 2, 8, 5, WHITE);
}
void guide_sheet(Canvas &c) {  // every picture in the menus, in the order of server/src/guide.rs
  static_assert(3 + ITEMS[0] + ITEMS[1] + ITEMS[2] + int(Go::Count) - 1 <= 10 * GUIDE_ROWS, "the sheet is too short");
  int n = 0;
  auto next = [&] {
    const int x = n % 10 * GUIDE_W, y = n / 10 * GUIDE_H;
    n++;
    c.x0 = x, c.y0 = y, c.x1 = x + GUIDE_W, c.y1 = y + GUIDE_H;  // nothing strays into the next one
    c.rect(x, y, GUIDE_W, GUIDE_H, C(0x3b477d));
    return std::pair<int, int>{x + GUIDE_W / 2, y + GUIDE_H / 2};
  };
  for (int t = 0; t < 3; t++) { const auto [x, y] = next(); tool_icon(c, Tool(t), x, y); }
  for (int t = 0; t < 3; t++)
    for (int i = 0; i < ITEMS[t]; i++) { const auto [x, y] = next(); thing_icon(c, Tool(t), i, x, y); }
  for (int w = 1; w < int(Go::Count); w++) { const auto [x, y] = next(); go_icon(c, Go(w), x, y); }
}

static void go_cells(Canvas &c, const Go *all, int n, int idx, int shift) {  // five in sight; None is the arrow back
  const int shown = std::min(5, n), from = std::clamp(idx - 2, 0, n - shown);
  const int x0 = W / 2 - shown * 27 / 2 + shift;
  c.rect(x0 - 2, 6, shown * 27 + 4, 24, NAVY);
  c.rect(x0 - 4, 8, shown * 27 + 8, 20, NAVY);
  if (from > 0) for (int i = 0; i < 4; i++) c.rect(x0 - 12 + i, 18 - i, 1, i * 2 + 1, WHITE);  // more that way
  if (from + shown < n) for (int i = 0; i < 4; i++) c.rect(x0 + shown * 27 + 11 - i, 18 - i, 1, i * 2 + 1, WHITE);
  for (int i = 0; i < shown; i++) {
    const int x = x0 + i * 27 + 13;
    if (from + i == idx) { c.rect(x - 12, 8, 24, 20, YELLOW); c.rect(x - 10, 10, 20, 16, C(0x3b477d)); }
    if (all[from + i] == Go::None) back_arrow(c, x, 18);
    else go_icon(c, all[from + i], x, 18);
  }
}

void go_row(Canvas &c, const Game &g, const Input &in) {  // what you two do
  if (g.trip > 0 || journey::active(g)) {  // home is all there is
    c.rect(106, 6, 28, 24, NAVY);
    c.rect(108, 8, 24, 20, YELLOW);
    c.rect(110, 10, 20, 16, C(0x3b477d));
    return cottage(c, 120, 18);
  }
  const Group group = group_of(g.pick);
  if (!g.sub || g.sweep > 0) {  // the groups: each by one of its own pictures
    static constexpr Go FACE[int(Group::Count)] = {Go::Door, Go::Play, Go::Party, Go::Boat, Go::School};
    go_cells(c, FACE, int(Group::Count), int(group), 0);
  }
  if (!g.sub && g.sweep == 0) return;
  Go all[int(Go::Count)] = {Go::None};  // the arrow back, then the things
  const int n = row(g, in, group, all + 1) + 1;
  const int at = g.back ? 0 : int(std::find(all + 1, all + n, g.pick) - all);
  const float gone = g.sub ? g.sweep / SWEEP : 1 - g.sweep / SWEEP;  // how far off to the right
  go_cells(c, all, n, g.sub ? at : -1, std::lround(gone * W));
}

static void tool_things(Canvas &c, const Game &g, int shift) {  // the arrow back, then what this tool can do
  const int t = int(g.tool), n = ITEMS[t] + 1, left = 120 - n * 11, x0 = left + shift;
  c.rect(x0 - 3, 6, n * 22 + 6, 24, NAVY), c.rect(x0 - 5, 8, n * 22 + 10, 20, NAVY);
  const int at = x0 + (g.back ? 0 : g.item[t] + 1) * 22;
  if (g.sub) c.rect(at, 8, 22, 20, YELLOW), c.rect(at + 2, 10, 18, 16, C(0x3b477d));
  back_arrow(c, x0 + 11, 18);
  for (int i = 0; i < ITEMS[t]; i++) thing_icon(c, g.tool, i, x0 + i * 22 + 33, 18);
}

static void name_plate(Canvas &c, const char *s) {  // what is picked, at the very bottom
  if (!s) return;
  const int w = int(strlen(s)) * 12;
  c.rect(W / 2 - w / 2 - 6, H - 18, w + 10, 18, NAVY);
  text(c, s, W / 2 - w / 2, H - 16, WHITE);
}

void tool_row(Canvas &c, const Game &g) {
  c.rect(79, 6, 82, 24, NAVY);
  c.rect(77, 8, 86, 20, NAVY);
  const int at = 81 + int(g.tool) * 27;
  c.rect(at, 8, 24, 20, YELLOW);
  c.rect(at + 2, 10, 20, 16, C(0x3b477d));
  for (int i = 0; i < 3; i++) tool_icon(c, Tool(i), 93 + i * 27, 18);
  if (!g.sub && g.sweep == 0) return;
  const float gone = g.sub ? g.sweep / SWEEP : 1 - g.sweep / SWEEP;  // how far off to the right
  const int left = 120 - (ITEMS[int(g.tool)] + 1) * 11;
  tool_things(c, g, std::lround(gone * (W - left + 5)));
}

Light light(const Input &in) {
  const int m = in.hour * 60 + in.now.mi;
  const bool n = m < in.rise - 30 || m >= in.set + 30;
  return {n, !n && (m < in.rise + 30 || m >= in.set - 30)};
}

void hut(Canvas &c, const Game &g, int x, bool n, float blow) {  // the door stays where it is, the house grows round it
  const int lv = home_level(g);
  const uint16_t wall = n ? C(0x4f3926) : lv < 1 ? C(0xc58a52) : C(0xf0dcb8), roof = n ? C(0x57241c) : C(0xb5452f);
  const uint16_t lit = n ? C(0xffcf5a) : C(0x8fd3f4), wood = n ? C(0x33241a) : C(0x8a5a32);
  const int l = lv < 2 ? 0 : 14, r = lv < 1 ? 32 : lv < 3 ? 42 : 56, top = lv < 3 ? 86 : 80;
  c.rect(x + r - 11, top - 16, 6, 14, n ? C(0x3a3a44) : C(0x8d8d98));  // chimney
  for (int i = 0; i < 4; i++) {
    const float k = std::fmod(g.t * .35f + i * .25f, 1.f);
    c.oval(x + r - 8 + int(k * (4 + blow * 26)), top - 19 - int(k * 22), 1 + int(k * 3), 1 + int(k * 3), n ? C(0x4a5270) : C(0xe6ecf2));
  }
  c.rect(x - l, top, l + r, 106 - top, wall);
  for (int i = 0; i < 13; i++) c.rect(x - l - 4 + i * 3 / 2, top - i, l + r + 8 - i * 3, 1, roof);
  c.rect(x + 11, 92, 10, 14, n ? C(0xffcf5a) : C(0x5a3a22));
  auto window = [&](int wx) {
    c.rect(wx, 90, 9, 8, wood);
    c.rect(wx + 1, 91, 7, 6, lit);
    c.rect(wx + 4, 91, 1, 6, wood);
  };
  if (lv >= 1) window(x + 27);
  if (lv >= 2) {
    window(x - 9);
    for (int k : {27, -9}) for (int i = 0; i < 3; i++) c.rect(x + k + i * 3, 98, 2, 2, n ? C(0x7a4a6a) : C(0xff6fa8));
  }
  if (lv >= 3) window(x + 42);
}

void lantern(Canvas &c, int x, bool n) {
  if (n)
    for (int j = -9; j <= 9; j++)
      for (int i = -9; i <= 9; i++)
        if (i * i + j * j < 85 && (i + j) % 2 == 0) c.rect(x + i, 85 + j, 1, 1, C(0xb58a3c));
  c.rect(x, 86, 2, 20, n ? C(0x2a2230) : DARK);
  c.rect(x - 2, 81, 6, 8, n ? C(0x2a2230) : DARK);
  c.rect(x - 1, 82, 4, 6, n ? C(0xffdf7a) : C(0xd8e4ea));
}

void lighthouse(Canvas &c, int x, bool n, float t) {
  if (n) {  // it turns
    const int far = 110 * std::cos(t * .7f), dir = far < 0 ? -1 : 1;
    for (int i = 4; i < far * dir; i++)
      for (int j = -i / 7 - 1; j <= i / 7 + 1; j++)
        if ((i + j) % 2 == 0) c.rect(x + i * dir, 46 + j, 1, 1, C(0xd8cf96));
  }
  for (int i = 0; i < 58; i++) {
    const int w = 5 + i / 14;
    c.rect(x - w, 52 + i, w * 2 + 1, 1, i / 12 % 2 ? (n ? C(0x7a2a2a) : RED) : n ? C(0x8a8fa8) : WHITE);
  }
  c.rect(x - 8, 50, 17, 3, n ? C(0x2a2230) : DARK);
  c.rect(x - 4, 41, 9, 9, n ? C(0xffe89a) : C(0xbfe3f2));
  c.rect(x, 41, 1, 9, DARK);
  for (int i = 0; i < 5; i++) c.rect(x - 6 + i, 40 - i, 13 - i * 2, 1, n ? C(0x7a2a2a) : RED);
  c.rect(x - 2, 101, 5, 9, n ? C(0x2a2230) : DARK);
}

// Who he is, small, by the garden: a branch for each one he has.
static void his_tree(Canvas &c, int x, bool n, int s, int boughs, int sway, uint32_t own) {
  if (!boughs) return;
  const uint16_t bark = n ? C(0x3d2a1c) : C(0x8a5a32), leaf = LEAF[n][s];
  static constexpr uint16_t BUD[] = {C(0xffc4dc), C(0xffe14d), C(0xe8574f), C(0xb58cff), C(0x8fd8ff), WHITE};
  const int shown = std::min(boughs, 24), crown = 104 - std::min(shown, 24);  // the trunk rises as he grows
  c.rect(x - 1, crown, 3, 116 - crown, bark);
  for (int i = 0; i < shown; i++) {  // fanned from the fork: the golden angle spreads them, whatever their number
    const float a = 0.25f + 2.64f * std::fmod(i * 0.618f + (own ? own % 1000 / 1000.f : 0.1f), 1.f), len = 9 + shown / 3 + i * 5 % 7 + (own ? int(dice(own, i) % 4) - 1 : 0);
    const int y0 = crown + i % 4 * 2, ex = x + int(std::lround(std::cos(a) * len)), ey = y0 - int(std::lround(std::sin(a) * len * 0.9f));
    for (int k = 1; k <= int(len); k++) c.rect(x + (ex - x) * k / int(len), y0 + (ey - y0) * k / int(len), 1, 2, bark);
    c.oval(ex + sway, ey, 3, 3, leaf);
    if (own && s && !n && i % 3 == 0) c.rect(ex + sway - 1, ey - 1, 2, 2, BUD[own % 6]);  // his own colour among the leaves
  }
}

int outdoors(Canvas &c, const Game &g, const Input &in, Light o) {
  const bool n = o.n, snow = in.sky == Sky::Snow;
  const int s = season(in.now.mo, in.south), isle = island_level(g);
  const float blow = wind(in);
  auto sway = [&](int x) { return int(std::lround(blow * 2.6f * std::sin(g.t * (1 + blow) + x))); };
  const int cam = std::clamp(int(g.x) - W / 2, 0, WORLD - W);
  sky(c, g, in, cam, n, o.dusk);
  c.rect(0, 74, W, H - 74, n ? C(0x10305c) : C(0x2a9fd6));
  for (int i = 0; i < 30; i++)
    c.rect((i * 41 + int(g.t * 6)) % 250 - 8, 78 + (i * 17) % 56, 6, 1, n ? C(0x2b5288) : C(0x7fd0ee));
  auto sx = [&](int wx) { return wx - cam; };
  const uint16_t ground = snow ? (n ? C(0x7c89a8) : C(0xeef4fa)) : GRASS[n][s];
  const uint16_t blade = BLADE[n][s];
  c.oval(sx(WORLD / 2), 116, WORLD / 2 - 14, 22, n ? C(0x6e6650) : C(0xf2d791));
  c.oval(sx(WORLD / 2), 108, WORLD / 2 - 40, 18, ground);
  const uint32_t own = gene(g, Gene::World);  // no two islands lie quite alike
  auto throw_ = [&](int salt, int n) { return own ? int(dice(own, salt) % n) : 0; };
  auto off = [&](int salt, int by) { return own ? throw_(salt, by * 2 + 1) - by : 0; };
  c.oval(sx(430 + off(1, 40)), 98, 90 + off(2, 20), 14 + off(3, 3), ground);  // hill
  const int tall = std::lround(g.grass * 10);
  for (int i = 0; i < 90; i++) c.rect(sx(70 + (i * 137 + throw_(4, 580)) % 580), 100 + (i * 7) % 15 - tall, 1, 3 + tall, blade);
  static constexpr uint16_t PETAL[4][2] = {{WHITE, C(0xdce8f4)}, {C(0xffe14d), C(0xff9fc8)}, {WHITE, C(0xff8fc0)}, {C(0xc9543a), C(0x9a5fb0)}};
  for (int i = 0; i < (s ? 24 : 8) + (isle > 0 ? 24 : 0) + throw_(6, 9) && !snow; i++) {  // flowers
    static constexpr uint16_t HIS[] = {C(0xff6f61), C(0xb58cff), C(0x6fc8ff), C(0xff9a3c), C(0xff5fa8), C(0xfff6c8)};
    int fx = sx(90 + (i * 199 + i / 24 * 61 + throw_(5, 540)) % 540), fy = 102 + (i * 11 + throw_(7, 14)) % 14;
    const uint16_t petal = n ? C(0x8888aa) : own && i % 3 == 0 ? HIS[own % 6] : PETAL[s][i % 2];
    c.rect(fx - 1, fy, 3, 1, petal);
    c.rect(fx, fy - 1, 1, 3, petal);
  }
  for (int i = 0; own && i < 7 + isle * 3; i++) {  // stones, toadstools and bushes, more as the island grows
    const int x = sx(95 + int(dice(own, 40 + i) % 520)), y = 101 + int(dice(own, 70 + i) % 9);
    switch (dice(own, 90 + i) % 3) {
      case 0: c.oval(x, y, 4, 2, n ? C(0x4a4f66) : C(0x9a9ca8)); c.rect(x - 2, y - 2, 3, 1, n ? C(0x6a6f86) : C(0xc4c6d0)); break;
      case 1: c.rect(x - 1, y - 2, 2, 4, n ? C(0x8a8a9a) : C(0xf6ead0)); c.oval(x, y - 3, 3, 2, n ? C(0x7a2a2a) : RED); c.rect(x - 1, y - 4, 1, 1, WHITE); break;
      default: c.oval(x, y - 1, 6, 4, LEAF[n][s ? s : 2]); c.oval(x + 4, y, 4, 3, BLADE[n][s]);
    }
  }
  if (isle > 3) {
    lighthouse(c, sx(36), n, g.t);
    const Feasting lf = feasting(in);
    feast_lighthouse(c, lf.which, lf.up - (g.carry > 0), sx(36), g.t);
  }
  const int left = 130 + off(8, 8), right = 455 + off(9, 14);
  tree(c, sx(left), n, s, sway(left));
  schoolhouse(c, sx(int(SCHOOL)), n);
  tree(c, sx(right), n, s, sway(right));
  palm(c, sx(625), n, sway(625));
  if (isle > 2) {  // a swing
    const int k = std::lround((1 + blow * 4) * std::sin(g.t * 1.6f));
    for (int side : {0, 11}) for (int i = 0; i < 26; i++) c.rect(sx(left + 8 + side) + k * i / 26, 71 + i, 1, 1, n ? C(0x6e6650) : PALE);
    c.rect(sx(left + 6) + k, 97, 16, 3, n ? C(0x3d2a1c) : C(0xc9693f));
  }
  if (isle > 1) for (int x : {222, 334, 605}) lantern(c, sx(x), n);
  if (s % 2)  // petals, then leaves, on the wind
    for (int i = 0; i < 10; i++) {
      const float k = std::fmod(g.t * .16f + i * .37f, 1.f);
      const int x = (i % 2 ? left : right) - 20 + i * 5 + int(k * (10 + blow * 70) + 4 * std::sin(k * 9 + i));
      c.rect(sx(x), 62 + int(k * 46), 2, 2, n ? LEAF[1][s] : s == 1 ? C(0xffc4dc) : i % 3 ? C(0xe08a35) : C(0xc9543a));
    }
  if (isle > 0 && s && !n && in.sky < Sky::Overcast)
    for (int i = 0; i < 4; i++) {  // butterflies
      static constexpr uint16_t WING[4] = {C(0xffe14d), C(0xff8fc0), WHITE, C(0x8fb8ff)};
      const int x = sx(170 + i * 130 + int(18 * std::sin(g.t * .7f + i * 2))), y = 88 + int(8 * std::sin(g.t * 1.3f + i)), w = int(g.t * 7 + i) % 2 ? 3 : 1;
      c.rect(x - w, y - 2, w, 4, WING[i]); c.rect(x + 1, y - 2, w, 4, WING[i]); c.rect(x, y - 1, 1, 4, INK);
    }
  c.oval(sx(548), 108, 26, 8, n ? C(0x1a3f6e) : C(0x55bce8));  // pond
  hut(c, g, sx(270), n, blow);
  const Feasting f = feasting(in);
  feast_outside(c, f.which, f.up - (g.carry > 0), sx(270), home_level(g), n, g.t);
  if (g.l.ship) rocket(c, sx(int(SHIP)), 110, 0, g.boards > 0 ? kin(g) : NOBODY, g.t, stage(g), mated(g) ? g.l.sweet : NOBODY);
  for (int i = 0; i < FINDS; i++)
    if (g.finds >> i & 1) find(c, i, sx(FIND_AT[i]), 110);
  his_tree(c, sx(int(GARDEN)), n, s, tree::boughs(g), sway(int(GARDEN)) / 2, gene(g, Gene::Tree));
  if (g.l.hobby[int(Hobby::Garden)] && !(g.hobby_t > 0 && g.hobby == Hobby::Garden)) garden(c, sx(int(GARDEN)) + 24, 116, knack(g, Hobby::Garden), 1, n, g.t);
  if (stage(g) >= Teen && !(g.trip > 0 && flies(g))) plane(c, sx(int(PLANE)) + 6, 114, 0, NOBODY, g.t, false, Grown);
  if (g.trip <= 0) boat(c, sx(692), 112 + int(1.5f * std::sin(g.t * 1.5f)), 18, 1, skill(g.trips));
  return cam;
}

constexpr uint16_t shade(uint16_t p, int r, int g, int b) {  // each out of 16
  return ((p >> 11) * r >> 4) << 11 | ((p >> 5 & 63) * g >> 4) << 5 | ((p & 31) * b >> 4);
}
constexpr uint16_t dim(uint16_t p) { return shade(p, 8, 8, 11); }


void fire(Canvas &c, int x, int y, int size, float t) {
  static constexpr uint16_t HEAT[3] = {C(0xe8542b), C(0xff9a35), C(0xffe27a)};
  c.rect(x - size, y - 2, size * 2 + 1, 3, DARK);
  for (int k = 0; k < 3; k++)
    for (int i = -size + k * 2; i <= size - k * 2; i++) {
      const float edge = 1 - std::fabs(float(i)) / (size + 1);
      const int h = edge * (size * 2 - k * size / 2) * (.75f + .25f * std::sin(t * (9 + k) + i * 1.7f));
      c.rect(x + i, y - 2 - h, 1, h, HEAT[k]);
    }
}

static bool new_years_bang(const Input &in) { return in.dated && in.now.mo == 12 && in.now.d == 31 && in.hour == 20; }

int hearth(int lv) { return lv < 3 ? 226 : 230; }

int indoors(Canvas &c, const Game &g, const Input &in, Light o) {
  const int lv = home_level(g), cam = std::clamp(int(g.x) - W / 2, 0, ROOM - W);
  auto sx = [&](float wx) { return int(wx) - cam; };
  constexpr int FLOOR = 94;
  static constexpr uint16_t WALL[4] = {C(0xa9763f), C(0xf5dab4), C(0xcfe3cf), C(0xf3d3c4)};
  static constexpr uint16_t LINE[4] = {C(0x936434), C(0xecd0a2), C(0xbfd8c0), C(0xeac3b2)};
  static constexpr uint16_t CLOTH[4] = {C(0x9a7a4a), C(0xc9556a), C(0x3f8f8a), C(0x7a5bb0)};
  c.rect(0, 0, W, FLOOR, WALL[lv]);
  if (lv == 0) for (int y = 12; y < FLOOR; y += 14) c.rect(0, y, W, 1, LINE[0]);  // bare planks
  else for (int x = 6; x < ROOM; x += 20) c.rect(sx(x), 0, lv == 2 ? 8 : 3, FLOOR, LINE[lv]);
  if (lv > 0) c.rect(0, FLOOR - 5, W, 5, lv == 3 ? WHITE : PALE);
  c.rect(0, FLOOR, W, H - FLOOR, lv < 3 ? C(0xa9703a) : C(0x9a5f35));
  for (int y = FLOOR; y < H; y += 10) c.rect(0, y, W, 1, C(0x8a5629));
  for (int x = 0; x < ROOM; x += 30) for (int k = 0; k < 4; k++) c.rect(sx(x + k * 17), FLOOR + k * 10, 1, 10, C(0x8a5629));

  // the window: the same sky as outside
  const int ww = lv < 1 ? 30 : lv < 3 ? 42 : 60, wx = sx(SOFA) - ww / 2, wy = 12, wh = lv < 1 ? 30 : 42;
  c.rect(wx - 3, wy - 3, ww + 6, wh + 6, lv == 3 ? WHITE : WOOD);
  c.x0 = std::max(0, wx); c.x1 = std::min(W, wx + ww); c.y0 = wy; c.y1 = wy + wh;
  sky(c, g, in, cam, o.n, o.dusk, wx + ww / 2 + 9, 54);
  c.rect(0, wy + wh - 10, W, 10, o.n ? C(0x10305c) : C(0x2a9fd6));
  falling(c, g, in, -99);
  if (new_years_bang(in)) fireworks(c, wx + 6, wx + ww - 6, wy + 8, wh / 3, g.t);
  c.x0 = c.y0 = 0; c.x1 = W; c.y1 = H;
  c.rect(wx + ww / 2 - 1, wy, 2, wh, lv == 3 ? WHITE : WOOD);
  c.rect(wx - 5, wy + wh + 3, ww + 10, 2, lv == 3 ? WHITE : DARK);
  if (lv >= 1) {
    c.rect(wx - 10, wy - 6, ww + 20, 2, DARK);
    for (int i = 0; i < wh + 4; i++) {
      const int w = 11 - (i > 18 && i < 30 ? 3 : 0);
      c.rect(wx - 8, wy - 4 + i, w, 1, CLOTH[lv]);
      c.rect(wx + ww + 8 - w, wy - 4 + i, w, 1, CLOTH[lv]);
    }
  }

  // door
  c.rect(sx(DOOR) - 13, 52, 27, 52, DARK);
  c.rect(sx(DOOR) - 11, 54, 23, 50, lv < 2 ? WOOD : C(0x3f8f6a));
  c.oval(sx(DOOR), 66, 5, 5, o.n ? C(0x27315e) : C(0x8fd3f4));
  c.rect(sx(DOOR) + 7, 80, 2, 3, YELLOW);
  c.rect(sx(DOOR) - 15, 104, 31, 4, C(0x7a8a4a));  // mat
  if (g.trophies) {  // his fish
    c.rect(sx(DOOR) - 25, 14, 51, 33, DARK);
    c.rect(sx(DOOR) - 23, 16, 47, 29, C(0xf0dcb8));
    for (int i = 0; i < 4; i++) if (g.trophies >> i & 1) fish(c, sx(DOOR) + (i < 2 ? -10 : -7) + i % 2 * 22, 23 + i / 2 * 14, i, 1);
  }

  if (lv >= 1) {
    c.oval(sx(FIRE), 117, 46, 9, CLOTH[lv]);  // rug
    c.oval(sx(FIRE), 117, 39, 7, C(0xf6e3bd));
    c.oval(sx(FIRE), 117, 35, 6, CLOTH[lv]);
  }

  // somewhere to sit
  const int s = sx(SOFA);
  if (lv == 0) {
    c.oval(s, 108, 17, 5, C(0xb0413a));
    c.oval(s, 106, 15, 4, C(0xd0594e));
  } else {
    const int hw = lv < 2 ? 18 : 31;
    c.rect(s - hw + 2, 74, hw * 2 - 3, 24, dim(CLOTH[lv]));
    c.rect(s - hw + 4, 76, hw * 2 - 7, 20, CLOTH[lv]);
    c.rect(s - hw, 94, hw * 2 + 1, 12, dim(CLOTH[lv]));
    c.rect(s - hw + 5, 93, hw * 2 - 9, 7, CLOTH[lv]);
    for (int k : {-1, 1}) c.oval(s + k * (hw - 2), 91, 4, 5, CLOTH[lv]), c.rect(s + k * (hw - 2) - 4, 91, 9, 14, CLOTH[lv]);
    for (int k : {-hw + 1, hw - 3}) c.rect(s + k, 106, 3, 3, DARK);
    if (lv >= 2) c.rect(s - 24, 83, 10, 10, YELLOW), c.rect(s + 15, 83, 10, 10, WHITE);
  }
  if (lv >= 2) {  // plant, lamp
    const int p = sx(74);
    c.rect(p - 5, 94, 11, 11, C(0xc9693f));
    for (int k : {-1, 0, 1}) c.oval(p + k * 6, 84 - (k == 0) * 7, 4, 9, k ? C(0x3f8f34) : C(0x4fae4a));
    const int q = sx(162);
    c.rect(q, 66, 2, 38, DARK);
    c.rect(q - 5, 103, 12, 2, DARK);
    for (int i = 0; i < 12; i++) c.rect(q - 3 - i / 2, 54 + i, 8 + i / 2 * 2, 1, C(0xffe9a8));
  }
  if (lv == 3) {  // books
    const int b = sx(172);
    c.rect(b, 40, 27, 65, WOOD);
    static constexpr uint16_t SPINE[5] = {RED, C(0x3f7fd0), C(0x4fae4a), YELLOW, C(0x7a5bb0)};
    for (int r = 0; r < 4; r++) {
      c.rect(b + 2, 43 + r * 15, 23, 13, DARK);
      for (int i = 0; i < 6 - r % 2; i++) c.rect(b + 3 + i * 4 - (r % 2 && i > 3), 45 + r * 15 + (i * r) % 3, 3, 11 - (i * r) % 3, SPINE[(i * 2 + r) % 5]);
    }
  }

  // fireplace
  const int f = sx(hearth(lv)), hw = lv < 1 ? 14 : lv < 3 ? 19 : 23;
  const uint16_t brick = lv < 1 ? STONE : lv < 3 ? C(0xb5563f) : C(0xe9e2d8), joint = lv < 1 ? C(0x75757f) : lv < 3 ? C(0x96442f) : C(0xcfc6ba);
  c.rect(f - hw + 7, 0, hw * 2 - 13, 68, brick);
  c.rect(f - hw, 68, hw * 2 + 1, 38, brick);
  for (int y = 4; y < 106; y += 6) {
    const int w = y < 68 ? hw - 7 : hw;
    c.rect(f - w, y, w * 2 + 1, 1, joint);
    for (int x = -w + (y % 12 ? 3 : 8); x < w; x += 10) c.rect(f + x, y, 1, 6, joint);
  }
  c.oval(f, 86, hw - 6, 9, SOOT);
  c.rect(f - hw + 6, 86, hw * 2 - 11, 20, SOOT);
  fire(c, f, 104, hw - 10, g.t);
  c.rect(f - hw - 3, 64, hw * 2 + 7, 5, lv < 1 ? C(0x75757f) : WOOD);
  c.rect(f - hw - 2, 106, hw * 2 + 5, 3, lv < 1 ? C(0x75757f) : STONE);
  if (lv == 3) {  // on the mantel
    c.rect(f - 15, 57, 3, 7, WHITE); c.rect(f - 14, 54, 1, 3, C(0xff9a35));
    c.rect(f + 13, 57, 3, 7, WHITE); c.rect(f + 14, 54, 1, 3, C(0xff9a35));
    c.rect(f - 10, 34, 21, 17, YELLOW); c.rect(f - 8, 36, 17, 13, C(0x8fd3f4));
    c.oval(f, 47, 6, 3, C(0x69b84a)); c.rect(f - 8, 47, 17, 2, C(0x2a9fd6));
  }

  // his shelf
  for (int r = 0; r < 2; r++) {
    c.rect(sx(SHELF) - 30, 45 + r * 20, 61, 3, lv < 1 ? DARK : WOOD);
    for (int k : {-24, 22}) c.rect(sx(SHELF) + k, 48 + r * 20, 2, 3, DARK);
  }
  for (int k = 0; k < 8; k++)
    if (g.kept >> k & 1) keepsake(c, Keep(k), sx(SHELF) - 22 + k % 4 * 15, 45 + k / 4 * 20);

  for (int i = 0; i < std::min(4, int(g.l.caps)); i++) mortar(c, sx(SHELF) - 16 + i % 2 * 32, 15 + i / 2 * 15);  // those who finished school

  if (g.l.cities) {  // from far away: a cabinet of eight
    const int x = sx(SHELF), wood = lv < 1 ? DARK : WOOD;
    c.rect(x - 32, 71, 65, 35, wood);
    for (int i = 0; i < CITIES; i++) {
      c.rect(x - 30 + i % 4 * 15 + (i % 4 > 1), 73 + i / 4 * 16, 15, 14, C(0xf6e3bd));
      if (g.l.cities >> i & 1) souvenir(c, i, x - 23 + i % 4 * 15 + (i % 4 > 1), 87 + i / 4 * 16);
    }
  }

  static constexpr int HANG[4][2] = {{74, 22}, {339, 30}, {419, 42}, {441, 42}};
  for (int i = 0; i < std::min(4, int(g.l.paints)); i++) painting(c, i, sx(HANG[i][0]), HANG[i][1]);

  // kitchen
  const int k = sx(STOVE + 28);
  const uint16_t iron = lv < 1 ? C(0x4a4a55) : lv < 3 ? C(0x5b6480) : C(0xd9e2ea);
  if (lv < 1) c.rect(k + 6, 0, 5, 76, C(0x3a3a44));  // stove pipe
  c.rect(k - 14, 76, 29, 29, iron);
  c.rect(k - 15, 74, 31, 3, lv < 3 ? C(0x2c303c) : C(0x8f9bab));
  c.rect(k - 9, 85, 19, 13, C(0x20222c));
  c.rect(k - 6, 91, 13, 5, int(g.t * 5) % 3 ? C(0xff9a35) : C(0xe8742b));
  for (int i = 0; i < 3; i++) c.rect(k - 8 + i * 7, 80, 2, 2, lv < 3 ? YELLOW : RED);
  c.rect(k - 8, 65, 15, 9, lv < 3 ? C(0xa8b0c0) : RED);  // pot
  c.rect(k - 10, 67, 19, 2, C(0x6a7284));
  c.rect(k - 9, 64, 17, 1, C(0x6a7284));
  if (lv >= 2) {  // cupboards
    c.rect(k - 22, 14, 44, 24, lv < 3 ? C(0xe9c58a) : WHITE);
    for (int i : {-21, 0}) {
      c.rect(k + i + 1, 16, 19, 20, lv < 3 ? C(0xd9ae6c) : C(0xe6ecf2));
      c.rect(k + i + (i ? 16 : 4), 26, 2, 3, DARK);
    }
  } else if (lv == 1) {
    c.rect(k - 18, 38, 36, 3, WOOD);
    for (int i = 0; i < 3; i++) c.rect(k - 14 + i * 11, 30, 7, 8, i == 1 ? RED : WHITE);
  }

  // bed: he lies in it, the blanket comes after him
  const int b = sx(BED);
  if (lv == 0) {
    c.oval(b, 109, 27, 7, C(0xc9a245));
    c.oval(b, 106, 24, 6, C(0xe3c265));
    for (int i = 0; i < 12; i++) c.rect(b - 26 + i * 37 % 52, 101 + i * 5 % 10, 4, 1, C(0xb48c35));
  } else {
    c.rect(b - 28, 66, 57, 40, DARK);
    c.rect(b - 26, 68, 53, 30, WOOD);
    if (lv == 3) {  // four posts and a canopy
      for (int p : {-30, 28}) c.rect(b + p, 22, 3, 86, DARK);
      c.rect(b - 32, 20, 65, 7, CLOTH[3]);
      for (int i = 0; i < 8; i++) c.oval(b - 28 + i * 8, 27, 4, 3, CLOTH[3]);
      for (int p : {-27, 22}) c.rect(b + p, 27, 6, 40, dim(CLOTH[3]));
    }
    c.rect(b - 26, 86, 53, 18, WHITE);
    c.oval(b, 84, 17, 6, C(0xe3ecf6));
  }
  if (lv == 3)  // fairy lights
    for (int i = 0; i < 40; i++) {
      static constexpr uint16_t LAMP[4] = {YELLOW, C(0xff6fa8), C(0x55c4e8), C(0x69d84a)};
      const int y = 3 + int(4 * std::fabs(std::sin(i * .52f)));
      c.rect(sx(i * 12), y, 12, 1, C(0x4f6a4a));
      c.rect(sx(i * 12) + 5, y + 1, 2, 2, LAMP[(i + int(g.t * 2)) % 4]);
    }
  return cam;
}

void blanket(Canvas &c, const Game &g, int x, bool dark) {
  static constexpr uint16_t WARM[4] = {C(0x8a9a5a), C(0xc9556a), C(0x3f8f8a), C(0x7a5bb0)};
  const int lv = home_level(g), y = lv ? 93 : 105, w = lv ? 27 : 17;
  auto col = [&](uint16_t p) { return dark ? dim(p) : p; };
  c.rect(x - w, y, w * 2 + 1, lv ? 15 : 8, col(WARM[lv]));
  c.rect(x - w, y, w * 2 + 1, 2, col(WHITE));
  for (int i = 0; i < w / 5; i++) c.rect(x - w + 4 + i * 10, y + 4 + i % 2 * 4, 3, 3, col(YELLOW));
}

void lamplight(Canvas &c, const Game &g, int cam) {  // dark, but for the fire
  const int lv = home_level(g), low = g.asleep ? 6 : 10;
  struct { int x, y, r; } lamps[2] = {{hearth(lv) - cam, 98, 76 + int(3 * std::sin(g.t * 7)) + int(2 * std::sin(g.t * 11))},
                                     {163 - cam, 62, lv >= 2 && !g.asleep ? 66 : 0}};
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      int k = low;
      for (auto &l : lamps) {
        const int d = (x - l.x) * (x - l.x) + (y - l.y) * (y - l.y), rr = l.r * l.r;
        if (d < rr) k = std::max(k, low + (16 - low) * (rr - d) / rr);
      }
      uint16_t &p = c.fb[y * W + x];
      p = shade(p, k, std::max(low, k - (k > low)), std::max(low + 2, k - 2));
    }
}

void doing(Canvas &c, const Game &g, int px, int py) {  // busy at home
  if (g.x == STOVE) {
    c.rect(px - 7, py - 15, 15, 4, WHITE);  // cook's hat
    for (int i : {-5, 0, 5}) c.oval(px + i, py - 18, 4, 4, WHITE);
    c.rect(px + 13, py - 2, 2, 8, PALE);
    c.oval(px + 14, py - 4, 2, 3, PALE);
    const int dish = skill(g.cooked), sx = px + 28;
    if (dish == 1) {  // a pie
      c.oval(sx, 71, 10, 5, C(0xe0a050));
      c.rect(sx - 11, 72, 23, 3, C(0xb87432));
      for (int i : {-5, 0, 5}) c.rect(sx + i, 68, 1, 3, C(0xb0413a));
    } else if (dish == 2) {  // a cake
      c.rect(sx - 11, 66, 23, 9, C(0xffc4dc)); c.rect(sx - 11, 70, 23, 2, WHITE);
      c.rect(sx - 7, 58, 15, 8, C(0xffc4dc)); c.rect(sx - 7, 58, 15, 2, WHITE);
      c.oval(sx, 55, 2, 2, RED);
    }
    for (int i = 0; i < 4; i++) {
      const float k = std::fmod(g.t * .6f + i * .25f, 1.f);
      c.oval(px + 28 + int(4 * std::sin(g.t * 2 + i * 2)), (dish == 2 ? 50 : 61) - int(k * 22), 1 + int(k * 3), 1 + int(k * 2), WHITE);
    }
  } else if (g.x == SOFA) {
    c.rect(px - 11, py + 5, 23, 10, C(0x3f7fd0));
    c.rect(px - 10, py + 4, 10, 9, WHITE);
    c.rect(px + 1, py + 4, 10, 9, WHITE);
    for (int i = 0; i < 3; i++) c.rect(px - 8, py + 6 + i * 2, 6, 1, STONE), c.rect(px + 3, py + 6 + i * 2, 6, 1, STONE);
    const float turn = std::fmod(g.t, 3.f);
    if (turn < .3f) c.rect(px + 4 - int(turn * 30), py + 1, 2, 11, WHITE);
  } else if (g.x == FIRE) {
    c.rect(px + 9, py + 4, 7, 7, WHITE);  // something hot
    c.rect(px + 16, py + 6, 2, 3, WHITE);
    c.rect(px + 10, py + 5, 5, 1, WOOD);
    c.rect(px + 11 + int(g.t * 2) % 2, py - 1, 1, 3, WHITE);
  }
}

void wipe(Canvas &c, float k, int x, int y) {  // black but for a circle, 0 shut .. 1 open
  const int r = k * 215;
  for (int j = 0; j < H; j++) {
    const int d = r * r - (j - y) * (j - y), w = d > 0 ? int(std::sqrt(float(d))) : -1;
    c.rect(0, j, w < 0 ? W : x - w, 1, 0);
    if (w >= 0) c.rect(x + w, j, W, 1, 0);
  }
}

void flat(Canvas &c, const Input &in) {  // a low battery, top-right corner
  if (in.battery >= 15) return;
  const int x = W - 24;
  c.rect(x, 6, 16, 9, WHITE);
  c.rect(x + 16, 9, 2, 3, WHITE);
  c.rect(x + 1, 7, 14, 7, NAVY);
  c.rect(x + 2, 8, 3, 5, RED);
}

void water(Canvas &c, const Game &g, bool n) {
  c.rect(0, 74, W, H - 74, n ? C(0x10305c) : C(0x2a9fd6));
  for (int i = 0; i < 30; i++) c.rect((i * 41 + int(g.t * 9)) % 250 - 8, 78 + (i * 17) % 56, 6, 1, n ? C(0x2b5288) : C(0x7fd0ee));
}

void which_way(Canvas &c, const Game &g, bool n) {  // one for each button, on its side
  for (int i : {0, 1}) {
    const int y = i ? 101 : 3, tip = i ? 130 : 5;
    c.rect(168, y, 60, 31, NAVY);
    c.rect(166, y + 2, 64, 27, NAVY);
    c.rect(188, y + 3, 38, 25, n ? C(0x3b477d) : C(0x8fd3f4));
    if (flies(g)) landmark(c, g.way[i] - CITY, 207, y + 27, 22, n, g.t);
    else place(c, g.way[i], 207, y + 27, 14, false, g.t);
    const int nudge = int(g.t * 2) % 2;
    for (int k = 0; k < 6; k++) c.rect(177 - k, i ? tip - 5 - k - nudge : tip + 5 + k + nudge, k * 2 + 1, 1, YELLOW);
  }
}

void sea(Canvas &c, const Game &g, const Input &in) {  // we go with him
  const Light o = light(in);
  const bool n = o.n, ask = asking(g);
  const float gone = g.span > 0 ? 1 - g.trip / g.span : 1, far = 1 - std::fabs(gone * 2 - 1);  // 0 home .. 1 there
  const int dir = g.early || gone > .5f ? -1 : 1;
  sky(c, g, in, int(-dir * g.t * 8), n, o.dusk, 120);
  water(c, g, n);
  if (g.place < NOWHERE && !g.early) place(c, g.place, 186, 76, 3 + int(far * 30), n, g.t);
  const int s = 34 - int(far * 34);  // home
  if (s > 3) {
    c.oval(34, 76, s, std::max(1, s / 6), n ? C(0x2a5238) : C(0x69b84a));
    c.rect(34 - s / 3, 76 - s / 3, std::max(1, s / 2), s / 3, n ? C(0x4f3926) : C(0xf0dcb8));
    for (int i = 0; i < s / 3; i++) c.rect(34 - s / 3 - 2 + i, 76 - s / 3 - i, std::max(1, s / 2 + 4 - i * 2), 1, n ? C(0x57241c) : C(0xb5452f));
  }
  c.rect(0, 77, W, 6, n ? C(0x10305c) : C(0x2a9fd6));
  const float leap = std::fmod(g.t, 23.f);
  if (!n && leap < 1.6f) {  // a dolphin
    const int x = 200 - leap * 26, y = 104 - 24 * std::sin(leap / 1.6f * 3.14f);
    c.oval(x, y, 9, 3, C(0x5f7fae));
    c.rect(x - 12, y + 1, 4, 2, C(0x5f7fae));
    c.rect(x, y - 6, 3, 4, C(0x5f7fae));
    c.rect(x + 8, y - 3, 3, 5, C(0x5f7fae));
    c.oval(x, 106, 8, 1, WHITE);
  }
  const int bob = std::lround(2 * std::sin(g.t * 1.7f)), px = 104, py = 92 + bob;
  const Face face = g.smile > 0 || g.cheer > 0 || (g.heart > 0 && !g.asleep) ? Face::Smile : Face::Normal;
  creature(c, kin(g), px, py, g.asleep, false, g.talk > 0, g.t, ask ? 0 : dir, face, me(g));
  dress(c, kin(g), px, py, stage(g), false, g.form);
  wear_all(c, g, px, py, false);
  beside_him(c, g, in, px + dir * 30, py + 14);
  boat(c, px, py + 7, 32, dir, skill(g.trips));
  for (int i = 0; i < 6; i++) c.rect(px - 32 + i * 12 - int(g.t * 6 * dir) % 6, 113 + i % 2, 7, 1, WHITE);  // foam
  if (g.asleep) for (int i = 0; i < 2; i++) zed(c, px + (dir > 0 ? 14 : -26) + i * 8, py - 18 - i * 8 - int(g.t * 2) % 4);
  falling(c, g, in, -100);
  if (g.heart > 0) heart(c, px, py - 26 - int((1.5f - g.heart) * 8));
  else if (in.mail && g.asleep && in.claude != Claude::Waiting) envelope(c, px + (dir > 0 ? -30 : 30), 74);
  else if (in.mail && !ask) { bubble(c, px + 16, 42, 26, 22); envelope(c, px + 28, 53); }
  if (ask) which_way(c, g, n);
}

void postcard(Canvas &c, const Game &g) {  // what he brought back
  constexpr int L = 40, T = 10, P = 160, Q = 115;
  const int wid = place::walk_id_for_card(g.card);
  const bool gold_frame = wid >= 0 && place::gold(g, uint8_t(wid));
  c.rect(L, T, P, Q, gold_frame ? C(0x8a6214) : C(0x33406e));
  c.rect(L - 2, T - 2, P, Q, gold_frame ? C(0xffd447) : WHITE);
  if (gold_frame) c.rect(L, T, P - 4, Q - 4, C(0xe0a92e));
  c.x0 = L + 4; c.x1 = L + P - 8; c.y0 = T + 4; c.y1 = T + Q - 8;
  const int city = int(g.card) - 1 - FINDS;
  if (city >= 0) {
    ground(c, city, false);
    landmark(c, city, 98, 92, 72, false, g.t);
  } else {
    c.rect(0, 0, W, 72, C(0x8fd3f4));
    c.oval(62, 27, 8, 8, YELLOW);
    c.rect(0, 72, W, H, C(0x2a9fd6));
    place(c, g.place < NOWHERE ? g.place : (g.card - 1) / 3, 112, 74, 44, false, g.t);
    c.oval(W / 2, 124, 100, 32, C(0xf2d791));
  }
  if (city < 0 || g.l.photo || gold_frame) {  // from the city only if he took one or found all 3
    portrait(c, g, 76, 96);
    creature(c, kin(g), 76, 96, false, false, false, g.t, 0, Face::Smile, me(g));
    dress(c, kin(g), 76, 96, stage(g), false, g.form);
  }
  c.oval(152, 87, 29, 27, YELLOW);
  c.oval(152, 87, 27, 25, C(0x3b477d));
  c.zoom = 3; c.ox = 152; c.oy = 107;
  if (city >= 0) souvenir(c, city, 152, 107);
  else find(c, g.card - 1, 152, 107);
  c.zoom = 1;
  if (g.card_note[0]) {  // S5.6: written postcard caption from Brain/Hub
    c.rect(L + 4, T + Q - 26, P - 12, 18, C(0xfff4d6));
    small_text(c, g.card_note, L + 7, T + Q - 24, INK, 24);
    if (strlen(g.card_note) > 24) small_text(c, g.card_note + 24, L + 7, T + Q - 16, INK, 24);
  }
  c.x0 = c.y0 = 0; c.x1 = W; c.y1 = H;
  if (gold_frame) {
    sparkle(c, L, T);
    sparkle(c, L + P - 4, T);
    sparkle(c, L, T + Q - 4);
    sparkle(c, L + P - 4, T + Q - 4);
  }
}

// The picture, z times as big, round a point that stays where it is. In place: from the edges to the point.
void magnify(uint16_t *fb, float z, int cx, int cy) {
  static uint8_t from[W];
  for (int x = 0; x < W; x++) from[x] = cx + int((x - cx) / z);
  const auto row = [&](int y) {
    uint16_t *to = fb + y * W;
    const uint16_t *src = fb + (cy + int((y - cy) / z)) * W;
    for (int x = 0; x < cx; x++) to[x] = src[from[x]];
    for (int x = W - 1; x >= cx; x--) to[x] = src[from[x]];
  };
  for (int y = 0; y < cy; y++) row(y);
  for (int y = H - 1; y >= cy; y--) row(y);
}

static void draw_made_prop(Canvas &c, const MadeThing &m, int x0, int y0) {
  if (m.w < 4 || m.h < 4) return;
  static constexpr uint16_t PAL[8] = {0, C(0xff3b30), C(0xffd447), C(0x4fae4a), C(0x3a9bd9), WHITE, C(0x8f5932), INK};
  for (int py = 0; py < m.h; py++)
    for (int px = 0; px < m.w; px++) {
      const uint8_t col = m.px[py * m.w + px];
      if (col > 0 && col < 8) c.rect(x0 + px, y0 + py, 1, 1, PAL[col]);
    }
}

void island(Canvas &c, const Game &g, const Input &in) {
  const Light o = light(in);
  const int lv = home_level(g), cam = g.inside ? indoors(c, g, in, o) : outdoors(c, g, in, o);
  const bool dark = g.inside && (o.n || g.asleep), bed = g.asleep && g.inside, busy = g.inside && g.doing > 0;
  if (dark) lamplight(c, g, cam);
  auto sx = [&](int wx) { return wx - cam; };
  if (!g.inside && g.made.kind == 2) draw_made_prop(c, g.made, sx(320), 114 - g.made.h);
  if (g.inside && g.made.kind == 3) draw_made_prop(c, g.made, sx(150), 112 - g.made.h);
  const uint16_t blade = BLADE[o.n][season(in.now.mo, in.south)];
  const bool fishes = fishing(g) || g.lost > 0;
  const int tall = g.inside ? 0 : std::lround(g.grass * 10);

  for (auto &a : g.apples)
    if (a.on && a.in == g.inside) {
      food(c, sx(a.x), int(a.y), a.kind);
      if (a.thrown && has_quirk(g, Quirk::Foodie)) sparkle(c, sx(a.x) + 7, int(a.y) - 7);  // he has seen it
    }
  int px = sx(g.x) + (g.dance > 0 ? std::lround(6 * std::sin(g.t * 4.5f)) : 0);
  int py = bed ? (lv ? 86 : 99) : busy && g.x == SOFA ? (lv ? 86 : 97) : 104;
  const bool sunk = busy && g.x == FIRE;  // eyes shut, warm
  const Face face = g.sulk > 0 && !g.asleep   ? Face::Back
                    : g.refuse > 0            ? Face::No
                    : g.smile > 0 || sunk || g.dance > 0 || g.haul_t > 0 || g.cheer > 0 ? Face::Smile
                    : busy && g.x == SHELF    ? Face::Back
                    : yawning(g, in)          ? Face::Yawn
                    : feeling(g) == Feeling::Angry ? Face::Cross : feeling(g) == Feeling::Sad || feeling(g) == Feeling::Lonely ? Face::Sad : Face::Normal;
  if (g.hug > 0 && !g.asleep) {  // it runs up to you
    c.zoom = g.hug > 2.5f ? 1 : 2;
    c.ox = px;
    c.oy = 112;
  }
  if (g.aside != Aside::None && !g.asleep && g.hug == 0) {
    c.zoom = aside_zoom(g);
    c.ox = px;
    c.oy = 112;
  }
  const uint16_t shade = !g.inside ? blade : dark ? C(0x3a2716) : C(0x7a4c25);
  if (g.guest > 0 && g.guest_in == g.inside && !(g.party > 0 && g.feast && g.who != NOBODY)) {  // at a party they stand with the guests
    const int away = std::lround(110 * std::max({0.f, g.guest - 59, 1 - g.guest}));  // slides in, slides out
    const int side = g.guest_x > g.x ? 1 : -1;
    if (g.who != NOBODY) friend_in(c, g, sx(g.guest_x), side, o.n, shade);
    else robot(c, sx(g.guest_x) + side * away, g.t, -side * 2, std::fmod(g.guest, 7.f) < 2, o.n, shade);
  }
  const bool feasts = g.party > 0 && g.feast;
  if (feasts) party(c, g, in, px, o.n, shade);
  if (g.boards > 0) return;  // he sits in the ship
  const int step = party_step(g), mid = px + step;
  px += step;
  if (bed && mated(g)) px -= 11;
  household(c, g, cam - step, mid, py, shade);
  const bool aware = !fishes && g.aside != Aside::None && !g.asleep, slips = std::fabs(g.slide) > 4 && !g.asleep;
  Show show = fishes ? fight(g) : aware ? aside(g) : Show{};
  if (slips) { show = {}; show.dir = g.dir; show.face = Face::Wow; show.moving = true; }
  // busy with his own things, he looks up at you now and then
  const bool glance = !fishes && !slips && (g.tools > 0 || ((busy || g.hobby_t > 0) && std::fmod(g.t, 9.f) > 7.8f));
  const bool cheese = (g.cheese || g.hold_b > AIM) && !fishes && !aware && !g.asleep;
  if (glance || cheese) show.face = Face::Smile;
  px += show.dx;
  if (py == 104) c.oval(px, py + 11, 12, 2, shade);
  py += show.dy;
  if ((g.greet > 0 || g.hug > 0 || g.party > 0 || g.dance > 0 || g.cheer > 0) && !g.asleep) py -= std::abs(int(6 * std::sin(g.t * 9)));  // hops
  const int looks = fishes || aware || slips ? show.dir : g.front || glance || cheese ? 0 : g.dir;
  const bool cool = g.emote_t > 0 && g.emote == Emote::Shades && looks == 0 && !g.asleep;
  creature(c, kin(g), px, py, g.asleep || sunk, g.moving || show.moving, g.eat > 0 || g.talk > 0 || party_turn(g) == Turn::Song, g.t, looks, face == Face::Normal ? show.face : face, me(g));
  if (g.stuffed > 0 && !g.asleep) {  // a belly like a drum
    const Look l = look(kin(g));
    const int in = std::lround(std::sin(g.t * 2.5f));
    c.oval(px, py + 5, 15 + in, 8, l.body);
    c.oval(px, py + 6, 11 + in, 6, l.belly);
    c.rect(px, py + 7, 2, 1, l.mark);
  }
  if (slips) puff(c, std::fmod(g.t * 2, 1.f), px - g.dir * 9, 114, -g.dir, C(0xd9c9a0));
  if (g.eat > 0) for (int i = 0; i < 6; i++) {  // crumbs
    const float k = std::fmod(g.t * 1.8f + i * .17f, 1.f);
    c.rect(px + g.dir * 3 + (i % 2 ? 1 : -1) * int(k * (4 + i * 2)), py + 4 - int(6 * k * (1 - k) * 2) + int(8 * k), 2, 2, i % 3 ? C(0xf0d8a0) : RED);
  }
  dress(c, kin(g), px, py - (g.moving ? int(g.t * 8) % 2 : 0), stage(g), bed, g.form, cool);
  wear_all(c, g, px, py - (g.moving ? int(g.t * 8) % 2 : 0), bed);
  if (cool) shades(c, px, py - 3 + 2 * (stage(g) == Baby), COOL - g.emote_t);
  if (bed) blanket(c, g, mid, dark);
  if (feasts && stage(g) == Grown && g.l.stars >= 10 && !g.wedding) mortar(c, px, py - 11);  // he finished school
  if (g.hobby_t > 0) hobby(c, g, in, px, py, o.n);
  if (busy) doing(c, g, px, py);
  if (g.work) laptop(c, g.t, px, py);
  if (fishes) tackle(c, g, px, py, mid, o.n);
  if (aware) aside_props(c, g, px, py);
  if (g.hug > 0 && !g.asleep && c.zoom > 1) heart(c, px + 20, py - 18);
  c.zoom = 1;
  if (g.glow_t > 0 && !g.asleep && g.hug == 0 && g.aside == Aside::None) {  // post-trip tan or red nose
    if (g.journey.afterglow == journey::RedNose) c.oval(px + g.dir * 3, py - 4, 2, 2, RED);
    else if (g.journey.afterglow == journey::Tan) { c.oval(px - 6, py - 2, 2, 1, C(0xd98048)); c.oval(px + 6, py - 2, 2, 1, C(0xd98048)); }
  }
  if (!g.inside && !g.asleep && (in.sky == Sky::Rain || in.sky == Sky::Storm) && g.hug == 0) {  // a leaf keeps it dry
    c.rect(px + 15, 78, 2, 34, C(0x3f8f34));
    c.oval(px + 4, 76, 24, 6, C(0x4fae4a));
    c.rect(px - 19, 76, 46, 1, C(0x2f8f4a));
  }
  if (g.refuse > 0 && !g.going) food(c, px + (g.dir > 0 ? 24 : -24), 108, g.item[0]);
  if (g.pet_t > 0) {
    const int sway = std::lround(6 * std::sin(g.t * 9));
    if (g.petting == 3) {  // held from both sides
      for (int s : {-1, 1}) {  // sleeves from the sides, hands on his flanks
        c.rect(px + (s < 0 ? -34 : 17), py - 1, 18, 7, C(0x3b6fb5));
        c.oval(px + s * 15, py + 2, 4, 4, C(0xffd9b0));
      }
    } else petting(c, px + sway, py - 26, g.petting);
  }
  const auto toys = [&](int px, int py, int side) {
    if (g.toy == 1)
      for (int i = 0; i < 5; i++) {
        const float k = std::fmod(g.t * .4f + i * .2f, 1.f);
        bubble_ring(c, px + side * (14 + i * 5) + std::lround(4 * std::sin(k * 7 + i)), py - int(k * 46), 3 + i % 2);
      }
    else if (g.toy == 2) balloon(c, px + side * 20, py - 28 + std::lround(8 * std::sin(g.t * 3)));
    else if (g.toy == 3) {
      drum(c, px + side * 24, 108, int(g.t * 5) % 2);
      for (int i = 0; i < 2; i++) {
        const float k = std::fmod(g.t * .8f + i * .5f, 1.f);
        note(c, px + side * (20 + i * 10), 90 - int(k * 40), i ? YELLOW : WHITE);
      }
    }
  };
  if (g.toy_t > 0) {
    toys(px, py, g.dir > 0 ? 1 : -1);
    if (together(g)) { const int bx = sx(buddy_x(g)); toys(bx, 104, bx > px ? 1 : -1); }  // the same, side by side
  }
  if (g.play == Play::Pass) {  // one throw a second, there and back
    const float n = 6 - g.play_t, k = n - int(n), way = int(n) % 2 ? 1 - k : k;
    const int to = sx(buddy_x(g)), side = to > px ? 1 : -1;
    ball(c, px + side * 14 + int((to - px - side * 24) * way), 102 - int(160 * k * (1 - k)));
  }
  if (g.ball.on) ball(c, g.ball.held ? px + g.dir * 14 : sx(g.ball.x), g.ball.held ? py + 4 : int(g.ball.y));
  if (tall)
    for (int i = 0; i < 160; i++) c.rect(sx(60 + (i * 97) % 600), 118 - tall + (i * 5) % 6, 1, tall, blade);
  const float dream = g.asleep ? std::fmod(g.t, 16.f) : 0;
  if (g.asleep && dream < 9)
    for (int i = 0; i < 2; i++) zed(c, px + 14 + i * 8, py - 18 - i * 8 - int(g.t * 2) % 4);
  if (g.heart > 0 && g.emote_t <= 0) heart(c, px, py - 30 - int((1.5f - g.heart) * 8));
  if (g.learnt > 0)
    for (int i = 0; i < 5; i++) if (int(g.t * 5 + i * 2) % 4) sparkle(c, px - 24 + i * 12, py - 28 - i % 2 * 12);
  if (g.dance > 0) {
    if (g.headphones) {  // Sprint 28.3: pixel headphones over ears during music beat dance
      c.rect(px - 10, py - 24, 21, 2, NAVY);
      c.rect(px - 11, py - 22, 3, 7, NAVY);
      c.rect(px + 9, py - 22, 3, 7, NAVY);
      c.rect(px - 12, py - 17, 4, 6, C(0xe06a3b));
      c.rect(px + 9, py - 17, 4, 6, C(0xe06a3b));
      c.rect(px - 11, py - 16, 2, 4, YELLOW);
      c.rect(px + 10, py - 16, 2, 4, YELLOW);
    }
    for (int i = 0; i < 4; i++) {
      static constexpr uint16_t TINT[4] = {WHITE, YELLOW, C(0xff9fc8), C(0xbdf0ff)};
      const float k = std::fmod(g.t * .7f + i * .25f, 1.f);
      note(c, sx(g.x) + (i % 2 ? 24 : -24) + int(5 * std::sin(k * 6 + i)), 98 - int(k * 50), TINT[i]);
    }
  }
  if (g.rainbow_t > 0.f) {  // Sprint 29.2: post-rain pixel rainbow arc
    static constexpr uint16_t RB[4] = {C(0xff5a5a), C(0xffd447), C(0x5ec250), C(0x64b5f6)};
    for (int b = 0; b < 4; b++)
      for (int x = 24; x <= 216; x += 2) {
        const float u = (x - 120) / 96.f;
        const int y = 16 + b * 2 + int(u * u * 34.f);
        c.rect(x, y, 2, 2, RB[b]);
      }
  }
  if (g.star_t > 0.f) {  // Sprint 29.2: streaking shooting star
    const float p = 1.f - g.star_t / 4.f;
    const int sx0 = int(g.star_x + p * 70.f), sy0 = 14 + int(p * 26.f);
    for (int k = 0; k < 14; k++) c.rect(sx0 - k * 2, sy0 - k, 1, 1, k < 4 ? WHITE : YELLOW);
    c.rect(sx0 - 1, sy0 - 1, 3, 3, WHITE);
  }
  if (g.moon_spirit) {  // Sprint 29.2: full-moon glowing visitor on the shore
    const int mx = sx(470), my = 96 + int(3 * std::sin(g.t * 3.f));
    c.oval(mx, my, 6, 7, C(0xc8f4ff));
    c.oval(mx, my - 1, 4, 4, WHITE);
    c.rect(mx - 2, my - 1, 1, 1, NAVY);
    c.rect(mx + 2, my - 1, 1, 1, NAVY);
  }
  if (g.wild_critter >= 0) {  // Sprint 29.1: Pokéwalker wild critter bouncing beside pet
    static constexpr uint16_t CT[4] = {YELLOW, C(0xe06a3b), C(0x5ec250), C(0x7ec8f2)};
    const int cx = px + (g.dir >= 0 ? 28 : -28);
    const int cy = 112 - std::abs(int(5 * std::sin(g.t * 7.f)));
    c.oval(cx, cy, 6, 5, CT[g.wild_critter % 4]);
    c.rect(cx - 2, cy - 1, 1, 1, NAVY);
    c.rect(cx + 2, cy - 1, 1, 1, NAVY);
    sparkle(c, cx, cy - 9);
  }
  if (g.greet > 0 && !g.asleep && g.emote_t <= 0) heart(c, px, 66);
  if (!g.asleep) {
    // Sprint 30.1: Personality-driven branching Grown/Elder evolution gear
    switch (evolution_form(g)) {
      case Evo::Professor:
        c.rect(px - 8, py - 24, 17, 2, NAVY);
        c.rect(px - 5, py - 26, 11, 2, NAVY);
        c.rect(px - 7, py - 15, 5, 3, C(0x7ec8f2));
        c.rect(px + 2, py - 15, 5, 3, C(0x7ec8f2));
        c.rect(px - 2, py - 14, 4, 1, NAVY);
        break;
      case Evo::Captain:
        c.rect(px - 9, py - 23, 19, 3, NAVY);
        c.rect(px - 7, py - 26, 15, 3, WHITE);
        c.rect(px - 2, py - 25, 4, 2, YELLOW);
        break;
      case Evo::Rockstar:
        c.rect(px - 8, py - 16, 6, 4, NAVY);
        c.rect(px + 2, py - 16, 6, 4, NAVY);
        c.rect(px - 2, py - 15, 4, 1, YELLOW);
        sparkle(c, px, py - 27);
        break;
      case Evo::Astral:
        c.oval(px, py - 27, 8, 2, C(0x7ec8f2));
        c.oval(px, py - 27, 5, 1, YELLOW);
        break;
      case Evo::Chef:
        c.oval(px - 4, py - 26, 4, 4, WHITE);
        c.oval(px + 4, py - 26, 4, 4, WHITE);
        c.oval(px, py - 28, 5, 4, WHITE);
        c.rect(px - 7, py - 23, 15, 3, WHITE);
        break;
      case Evo::None: break;
    }
    // Sprint 30.2: 1-in-64 Shiny sparkle aura
    if (is_shiny(g.id)) {
      const int ph = int(g.t * 4.f) % 4;
      sparkle(c, px - 16 + ph * 2, py - 22 + (ph % 2) * 8);
      sparkle(c, px + 16 - ph * 2, py - 14 - (ph % 2) * 8);
    }
  }
  if (g.sulk > 0 && !g.asleep) {  // a small dark cloud of its own
    c.oval(px, 70, 11, 5, C(0x59627a));
    c.oval(px + 6, 66, 7, 5, C(0x59627a));
  }
  const bool right = mated(g) ? g.mate_x < g.x && (g.guest <= 0 || g.guest_x < g.x) : g.guest > 0 && g.guest_x < g.x;  // where there is room
  if (g.hug == 0) beside_him(c, g, in, bed && mated(g) ? px - 34 : px + (right ? 30 : -30), 116);
  if (in.mail && g.asleep && in.claude != Claude::Waiting) envelope(c, px - 30, 74);
  const float z = 1 + g.zoom * g.zoom * (3 - 2 * g.zoom);
  int at = px;
  if (z > 1) {  // from here on nothing grows: the bubbles, the rain
    at = std::clamp(mid, 0, W - 1);
    magnify(c.fb, z, at, 112);
    px = std::min<int>(W - 50, at + std::lround((px - at) * z + 12 * (z - 1)));  // a bubble starts beside his head
  }
  if (dream >= 9) {  // he dreams
    bubble(c, px + 13, 34, 32, 26);
    const int bx = px + 29, by = 48 + int(2 * std::sin(g.t * 3));
    switch (int(g.t / 16) % 4) {
      case 0: apple(c, bx - 7, by); apple(c, bx + 7, by + 2); break;
      case 1: ball(c, bx + int(7 * std::sin(g.t * 2)), 53 - std::abs(int(9 * std::sin(g.t * 4)))); break;
      case 2:  // off to sea
        c.rect(bx - 13, 53, 27, 4, C(0x2a9fd6));
        c.rect(bx - 7, by + 2, 15, 4, WOOD);
        c.rect(bx, by - 9, 1, 11, DARK);
        for (int i = 0; i < 9; i++) c.rect(bx + 1, by - 8 + i, i, 1, RED);
        break;
      case 3: heart(c, bx, by - 2); break;
    }
  }
  if (g.inside) {  // Sprint 11: owned home things (Globe, Cactus, Star lights, Aquarium, Record player)
    if (shop::owns(g, 12)) { const int gx = sx(256); c.oval(gx, 96, 5, 5, C(0x3a9bd9)); c.oval(gx - 1, 95, 2, 2, C(0x5ec250)); c.rect(gx - 3, 102, 7, 2, WOOD); }
    if (shop::owns(g, 13)) { const int cx = sx(152); c.rect(cx - 2, 92, 5, 10, C(0x3f8f34)); c.rect(cx - 5, 95, 3, 2, C(0x3f8f34)); c.rect(cx - 4, 102, 9, 4, C(0xb5452f)); }
    if (shop::owns(g, 14)) for (int i = 0; i < 8; i++) c.rect(sx(60 + i * 48), 22 + (i % 2) * 4, 2, 2, (int(g.t * 3) + i) % 2 ? YELLOW : WHITE);
    if (shop::owns(g, 15)) { const int ax = sx(320); c.rect(ax - 14, 86, 28, 16, C(0x2a9fd6)); c.rect(ax - 15, 85, 30, 1, WOOD); c.rect(ax - 15, 102, 30, 2, WOOD); if (g.trophies) fish(c, ax + int(6 * std::sin(g.t * 2)), 94, 0, std::cos(g.t * 2) > 0 ? 1 : -1); }
    if (shop::owns(g, 16)) { const int rx = sx(174); c.rect(rx - 8, 94, 16, 8, WOOD); c.oval(rx, 93, 6, 2, INK); if (int(g.t * 3) % 2) note(c, rx + 8, 84, YELLOW); }
  } else {  // Sprint 11: owned garden things (Swing, Lanterns, Bird house)
    if (shop::owns(g, 17)) { const int sx0 = sx(440); c.rect(sx0 - 12, 72, 2, 38, WOOD); c.rect(sx0 + 12, 72, 2, 38, WOOD); c.rect(sx0 - 12, 72, 26, 2, WOOD); c.rect(sx0 - 5, 74, 1, 24, WHITE); c.rect(sx0 + 5, 74, 1, 24, WHITE); c.rect(sx0 - 7, 98, 15, 3, RED); }
    if (shop::owns(g, 18)) for (int i = 0; i < 3; i++) c.oval(sx(220 + i * 70), 66, 4, 5, (o.n ? YELLOW : C(0xff9a35)));
    if (shop::owns(g, 19)) { const int bx = sx(476); c.rect(bx, 86, 2, 24, WOOD); c.rect(bx - 5, 76, 12, 10, C(0xe0894a)); c.oval(bx + 1, 81, 2, 2, INK); }
  }
  if (g.gift_box >= 0) {  // Sprint 12: wrapped gift box in front of him!
    const int gx = px + (g.dir > 0 ? 22 : -22), wobble = int(2 * std::sin(g.t * 14));
    c.rect(gx - 7 + wobble, 100, 15, 11, RED);
    c.rect(gx - 1 + wobble, 100, 3, 11, YELLOW);
    c.rect(gx - 7 + wobble, 104, 15, 3, YELLOW);
    c.oval(gx - 3 + wobble, 98, 3, 2, YELLOW); c.oval(gx + 3 + wobble, 98, 3, 2, YELLOW);
  }
  if (g.inside) {
    const Feasting f = feasting(in);
    feast_room(c, f.which, f.up - (g.carry > 0), cam, hearth(home_level(g)), home_level(g), g.t);
  }
  if (const Feast left = left_by(g, in); left != Feast::None)
    feast_trace(c, left, g.inside ? sx(hearth(home_level(g))) - 34 : sx(270) + 10);
  if (const Feast who = visitor(g, in); who != Feast::None && !g.asleep) {
    const int gx = px + (px < 120 ? 42 : -42);
    feast_guest(c, who, gx, g.t);
    if (who == Feast::Halloween) { bubble(c, gx - 48, 40, 96, 20); small_text(c, "trick or treat!", gx - 44, 47, INK, 15); }
  }
  if (g.carry > 0) {  // the box of decorations, in front of him
    const int bx = px + (g.dir > 0 ? 14 : -14);
    c.rect(bx - 7, 98, 15, 10, C(0xb98a52)); c.rect(bx - 7, 98, 15, 2, C(0x8a5a32)); c.rect(bx - 1, 98, 3, 10, C(0xe8d3a8));
    c.oval(bx - 3, 96, 2, 2, RED); c.oval(bx + 3, 95, 2, 2, YELLOW);
  }
  if (!g.inside) {
    const Festival fest = festival(g, in);
    const int fx = sx(330);
    if (fest == Festival::SpringBreak) {  // cherry blossoms
      for (int i = 0; i < 6; i++) c.oval(sx(300 + i * 20), 40 + (int(g.t * 14 + i * 17) % 68), 2, 2, C(0xffa6c9));
    } else if (fest == Festival::BeachDay) {  // umbrella
      c.rect(fx, 86, 2, 24, WHITE); c.oval(fx + 1, 86, 14, 5, RED); c.oval(fx + 1, 86, 6, 5, WHITE);
      const int cx = fx + 26 + int(6 * std::sin(g.t * .8f));  // and a crab, going sideways
      c.oval(cx, 111, 6, 4, C(0xe8603a));
      for (int d : {-1, 1}) { c.oval(cx + d * 8, 106, 2, 2, C(0xe8603a)); c.rect(cx + d * 5, 108, 2, 2, C(0xe8603a)); c.rect(cx + d * 5, 115, 2, 2, C(0xe8603a)); c.rect(cx + d * 2, 105, 1, 3, INK); }
    } else if (fest == Festival::Valentine) {
      heart(c, fx, 82 - int(std::fabs(std::sin(g.t * 3)) * 10));
    } else if (fest == Festival::NewYear) {  // fireworks
      for (int i = 0; i < 6; i++) sparkle(c, fx - 24 + i * 10, 32 + (i % 3) * 14);
    } else if (fest == Festival::Harvest) {
      c.oval(fx, 106, 9, 5, C(0xd97b29)); c.oval(fx, 104, 7, 2, C(0xf5c842));
    } else if (fest == Festival::PetBirthday || fest == Festival::OwnerBirthday) {  // cake & balloon
      c.rect(fx - 8, 102, 17, 9, WHITE); c.rect(fx - 8, 102, 17, 3, C(0xff8fab));
      c.rect(fx, 97, 2, 5, YELLOW); c.rect(fx, 95, 2, 2, RED);
      balloon(c, fx + 18, 82 + int(3 * std::sin(g.t * 3)));
    }
    if (egg_hunt_on(in))
      for (int k = 0; k < EGGS; k++)
        if (!egg_found(g, in.now, k)) feast_egg(c, sx(egg_at(k)), k);
    falling(c, g, in, at, z);
    if (new_years_bang(in)) fireworks(c, 12, 228, 22, 36, g.t);
  }

  if (g.party > 0)  // something new at home
    for (int i = 0; i < 40; i++) {
      static constexpr uint16_t BIT[4] = {YELLOW, C(0xff6fa8), C(0x55c4e8), C(0x69d84a)};
      c.rect((i * 53 + int(5 * std::sin(g.t * 3 + i))) % W, (i * 37 + int(g.t * 55)) % H, 3, 2, BIT[i % 4]);
    }
  if (g.found > 0 && !g.asleep) {
    bubble(c, px + 13, 44, 26, 24);
    keepsake(c, g.gift, px + 26, 62);
  }
  if (g.haul_t > 0 && g.haul_t < HAUL - .6f) {
    bubble(c, px + 13, 38, 36, 26);
    fish(c, px + 33, 51, g.haul - 1, 1);
    if (g.haul == 4) for (int i : {0, 1}) if (int(g.t * 4) % 2 == i) sparkle(c, px + 19 + i * 24, 43 + i * 15);
  } else if (fishes && g.bite > 0) {
    bite_sign(c, g, mid);
  }
  else if (g.emote_t > 0 && !g.asleep && g.found <= 0 && g.door <= 0) {
    says(c, g, z > 1 ? at : px, std::lround(48 - 20 * (z - 1)));
  }
  const bool quiet = g.asleep || g.emote_t > 0 || busy || g.eat > 0 || g.refuse > 0 || g.heart > 0 || g.greet > 0 || g.sulk > 0 || g.hug > 0 ||
                     g.ball.on || g.found > 0 || g.party > 0 || g.door > 0 || g.dance > 0 || g.casts > 0 || g.haul_t > 0 || g.lost > 0 || g.aside != Aside::None || g.hobby_t > 0 || g.play != Play::None;
  const Want w = want(g);
  const int tx = std::min(px + 16, W - 28);  // the bubble stays in the picture at the island's end
  if (!quiet && in.mail) {
    bubble(c, tx, 46, 26, 22);
    envelope(c, tx + 12, 57);
  } else if (!quiet && w != Want::None) {
    bubble(c, tx, 46, 24, 22);
    const int bx = tx + 12, by = 57;
    if (w == Want::Food) apple(c, bx, by + 1);
    if (w == Want::Rest) moon(c, bx, by, WHITE);
    if (w == Want::Play) ball(c, bx, by);
    if (w == Want::Love) heart(c, bx, by - 2);
  }
  if (g.door > 0) wipe(c, std::fabs(g.door / (DOOR_TIME / 2) - 1), at, 100);
}
// Claude: the character it sent on the left, what it is at on the right.
static int wrap(Canvas &c, const char *s, int x, int y, int wide, int rows, uint16_t col) {
  for (int r = 0; r < rows && *s; r++, y += 10) {
    int n = int(strlen(s));
    if (n > wide) {
      n = wide;
      while (n > wide - 10 && s[n] != ' ') n--;
      if (s[n] != ' ') n = wide;
    }
    small_text(c, s, x, y, col, n);
    s += n;
    while (*s == ' ') s++;
  }
  return y;
}
void buddy_face(Canvas &c, const Game &g, const Input &in) {
  static const char *const MOOD[] = {"asleep", "idle", "working", "asks you", "hooray", "dizzy", "thank you"};
  constexpr int SIDE = 96, X = 101, WIDE = 23;
  const PackFace *f = in.face;
  const bool art = f && (f->px || f->words);
  const uint16_t bg = art ? f->bg : C(0x141a3a), fg = art ? f->fg : WHITE, dim = art ? f->dim : C(0x8d95ad);
  c.rect(0, 0, W, H, bg);
  if (f && f->px) {
    const int left = (SIDE - f->w) / 2, top = (H - f->h) / 2;
    for (int y = std::max(0, -top); y < std::min(f->h, H - top); y++)
      for (int x = std::max(0, -left); x < std::min(f->w, SIDE - left); x++) c.rect(left + x, top + y, 1, 1, f->px[y * f->w + x]);
  } else if (f && f->words) {
    const int n = std::min<int>(int(strlen(f->words)), 16);
    small_text(c, f->words, (SIDE - n * 6) / 2, 62, f->body, n);
  } else if (f && f->coming >= 0) {
    char s[16];
    std::snprintf(s, sizeof s, "%d%%", std::min(f->coming, 100));
    spark(c, SIDE / 2, 52, 14);
    text(c, s, SIDE / 2 - int(strlen(s)) * 6, 82, fg);
  } else {
    spark(c, SIDE / 2, H / 2, 22);
  }
  text(c, MOOD[int(buddy_mood(g, in))], X, 5, fg);
  const Said *s = in.said;
  if (in.claude == Claude::Off || !s) return;
  int y = wrap(c, s->msg, X, 25, WIDE, 2, fg) + 2;
  char line[32];
  const long long t = s->today ? s->today : s->tokens;
  if (t >= 1000000) std::snprintf(line, sizeof line, "%lld.%lldM tokens", t / 1000000, t / 100000 % 10);
  else std::snprintf(line, sizeof line, "%lld%s tokens", t >= 1000 ? t / 1000 : t, t >= 1000 ? "K" : "");
  small_text(c, line, X, y, C(0xd97757), WIDE);
  y += 14;
  for (int i = 0; i < s->lines && y < H - 8; i++, y += 10) small_text(c, s->entries[i], X, y, dim, WIDE);
}
}  // namespace draw
using namespace draw;

const char *menu_name(const Game &g) {
  // the same names as the Hub's guide, server/src/guide.rs
  static constexpr const char *TOOL[3] = {"Food", "Hand", "Play"};
  static constexpr const char *THING[3][6] = {{"Apple", "Fish", "Bread", "Cake", "Carrot", "Cheese"}, {"Pat", "Tickle", "Brush", "Hug"}, {"Ball", "Bubbles", "Balloon", "Drum"}};
  static constexpr const char *GO[] = {"House", "Boat", "Dance", "Fishing", "School", "Party", "Date", "Paint", "Garden", "Kite", "Guitar", "Stars", "Fly", "Trip", "Rocket", "Album", "Holiday", "Shop", "Wardrobe", "Village", "Play", "Ride", "Visit", "Outing", "Claude"};
  static constexpr const char *GROUP[] = {"Home", "Play", "Friends", "Travel", "Town"};
  static_assert(sizeof(GO) / sizeof(*GO) == int(Go::Count) - 1, "a name for each");
  static_assert(sizeof(GROUP) / sizeof(*GROUP) == int(Group::Count), "a name for each group");
  if (g.screen != Screen::Island || g.tools <= 0) return nullptr;
  if (g.going) {
    if (g.trip > 0 || journey::active(g) || g.pick == Go::None) return GO[0];
    if (!g.sub) return GROUP[int(group_of(g.pick))];
    return g.back ? "Back" : GO[int(g.pick) - 1];
  }
  const int t = int(g.tool);
  if (!g.sub) return TOOL[t];
  return g.back ? "Back" : THING[t][g.item[t]];
}

void render(const Game &g, const Input &in, uint16_t *fb) {
  Canvas c{fb};
  if (in.pair >= 0) return pair_face(c, in.pair);
  if (g.screen == Screen::Ask) return ask_face(c, g, in);
  if (g.screen == Screen::Buddy) return buddy_face(c, g, in);
  const auto over = [&] { if (g.hold_b > AIM) viewfinder(c, g.hold_b); if (g.print_t > 0) print(c, g, in); };
  if (g.screen == Screen::Album) return album(c, g, in);
  if (g.screen == Screen::Island && g.scene != Scene::None) {
    scene(c, g, in);
    if (g.fade > 0) wipe(c, 1 - g.fade / (DOOR_TIME / 2), W / 2, 90);
    over();
    line_mark(c, in);
    return flat(c, in);
  }
  if (g.screen == Screen::Island) {
    const bool away = g.trip > 0 || journey::active(g);
    if (g.tools > 0 && !(g.card && !away)) c.under = 32;  // the menu will be drawn over this
    if (journey::active(g)) holiday(c, g, in);
    else if (away && flies(g)) abroad(c, g, in);
    else if (away) sea(c, g, in);
    else island(c, g, in);
    if (g.fade > 0) wipe(c, 1 - g.fade / (DOOR_TIME / 2), W / 2, 90);
    if (g.card && !away) postcard(c, g);
    else if (g.tools > 0) {
      g.going ? go_row(c, g, in) : tool_row(c, g);
      if (g.names) name_plate(c, menu_name(g));
    }
    over();
    if (g.tools == 0 && !(g.card && !away) && !asking(g) && !journey::asking_choice(g)) {
      if (away || !g.inside) air(c, g, in);
      line_mark(c, in);
    }
    if (g.talking) {  // Level 5 Push-to-Talk listening indicator
      c.rect(6, 6, 36, 14, RED);
      if (int(g.t * 4) % 2 == 0) c.oval(13, 13, 3, 3, WHITE);
      small_text(c, "MIC", 20, 10, WHITE, 3);
    }
    if (g.shell_pop > 0) {  // shell coin flies to top-right corner for 2s
      c.rect(172, 6, 62, 18, NAVY);
      shell_icon(c, 183, 15);
      number(c, g.shop.shells, 4, 194, 10, 2, YELLOW);
    } else if (in.dock && in.dated) {  // Sprint 28.4: USB-C Desk Dock live clock badge
      c.rect(182, 6, 52, 16, NAVY);
      c.oval(188, 14, 2, 2, YELLOW);
      char clk[6] = {char('0' + in.now.h / 10), char('0' + in.now.h % 10), ':', char('0' + in.now.mi / 10), char('0' + in.now.mi % 10), 0};
      small_text(c, clk, 195, 10, WHITE, 5);
    }
    return flat(c, in);
  }
  c.rect(0, 0, W, H, C(0x141a3a));
  for (int i = 0; i < 40; i++) c.rect((i * 67) % 238, (i * 29) % 90, 1, 1, C(0xcfd6ff));
  if (g.screen == Screen::Clock) return clock_face(c, g);
  if (g.screen == Screen::Setup) return setup_face(c, g, in);
  if (g.screen == Screen::Mail) { mail_face(c, g, in); return line_mark(c, in); }
  c.oval(W / 2, 140, 190, 30, C(0x2a5238));
  if (g.screen == Screen::Eggs) {
    for (int i : {-1, 1, 0}) {  // the one you hold is in the middle
      const int x = W / 2 + i * 78, wobble = i ? 0 : std::lround(2 * std::sin(g.t * 8));
      c.oval(x, 108, i ? 17 : 25, 5, i ? C(0x1b3a27) : YELLOW);
      egg(c, g.nest[(g.egg + i + g.eggs) % std::max(1, g.eggs)], x + wobble, i ? 82 : 72, i ? 22 : 33);
    }
    return;
  }
  const int x = W / 2;
  if (g.hatch < 2) {
    int wobble = std::lround((1 + g.hatch * 2) * std::sin(g.t * 20));
    egg(c, kin(g), x + wobble, 74, 36);
    for (int i = 0; i < int(g.hatch * 8); i++)  // crack
      c.rect(x + wobble - 24 + i * 4, 70 + (i % 2 ? 5 : -1), 5, 2, INK);
  } else {
    creature(c, kin(g), x, 90, false, false, false, g.t, 0, Face::Normal, Baby);
    c.oval(x - 26, 106, 14, 7, look(kin(g)).shell);
    c.oval(x + 27, 107, 13, 6, look(kin(g)).shell);
    heart(c, x, 48);
  }
}
