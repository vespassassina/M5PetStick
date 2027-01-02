#include "draw.h"
#include "font.h"
#include <cmath>
#include <cstdio>
// The outings: the menu of places, and the twenty-four places themselves.
namespace draw {
namespace {
constexpr int COLS = 5, CW = 48, CH = 22;

void tri(Canvas &c, int x, int y, int half, int high, uint16_t col) {  // a peak standing on y
  for (int i = 0; i < high; i++) { const int w = half * (high - i) / high; c.rect(x - w, y - 1 - i, w * 2 + 1, 1, col); }
}
void line(Canvas &c, int x0, int y0, int x1, int y1, uint16_t col, int thick = 1) {
  const int n = std::max({std::abs(x1 - x0), std::abs(y1 - y0), 1});
  for (int i = 0; i <= n; i++) c.rect(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, thick, thick, col);
}
void bands(Canvas &c, int from, int to, const uint32_t *col, int n) {  // a sky or a sea, darker going one way
  for (int i = 0; i < n; i++) c.rect(0, from + (to - from) * i / n, W, (to - from) / n + 1, C(col[i]));
}
void day_sky(Canvas &c, float t) {
  static constexpr uint32_t SKY[3] = {0x6fc0ee, 0x8fd3f4, 0xb4e4f8};
  bands(c, 0, 94, SKY, 3);
  c.rect(0, 94, W, H - 94, C(SKY[2]));  // so no scene leaves a gap above its ground
  for (int i = 0; i < 2; i++) {
    const int x = int(std::fmod(t * (3 + i) + i * 130, 300.f)) - 30, y = 24 + i * 12;
    c.oval(x, y, 12, 4, WHITE); c.oval(x + 6, y - 3, 7, 4, WHITE);
  }
}
void stars(Canvas &c, float t, int to, int n) {
  for (int i = 0; i < n; i++) if ((int(t * 2) + i) % 7) c.rect((i * 53 + 11) % W, 15 + (i * 29) % to, 1 + i % 2, 1 + i % 2, i % 4 ? WHITE : C(0xfff3b0));
}
void tree(Canvas &c, int x, int y, int r) {
  c.rect(x - 2, y - r - 6, 5, r + 6, WOOD);
  c.oval(x, y - r - 12, r, r, C(0x3f8f45)); c.oval(x - r / 3, y - r - 16, r / 2, r / 2, C(0x5aae52));
}
void pine(Canvas &c, int x, int y, int high, uint16_t col) {
  c.rect(x - 1, y - 5, 3, 5, DARK);
  for (int i = 0; i < 3; i++) tri(c, x, y - 4 - i * high / 5, high / 3 - i * 2, high / 2, col);
}
void palm(Canvas &c, int x, int y, int high, float t) {
  const int tip = x + high / 6, sway = int(std::sin(t * 2) * 2);
  line(c, x, y, tip, y - high, C(0x9a6a3a), 4);
  for (int s : {-1, 1}) for (int k = 0; k < 3; k++) {
    const int ex = tip + s * (24 - k * 4) + sway, ey = y - high + 12 - k * 9;
    line(c, tip, y - high, (tip + ex) / 2, ey - 8, C(0x2f8f45), 3);
    line(c, (tip + ex) / 2, ey - 8, ex, ey, C(0x3fa850), 3);
  }
  c.oval(tip - 2, y - high + 4, 3, 3, WOOD); c.oval(tip + 4, y - high + 4, 3, 3, WOOD);
}
void awning(Canvas &c, int x, int y, int w, uint16_t a, uint16_t b) {
  for (int i = 0; i < w; i += 10) {
    const uint16_t col = (i / 10) % 2 ? b : a;
    c.rect(x + i, y, std::min(10, w - i), 11, col);
    c.oval(x + i + 5, y + 11, 4, 3, col);
  }
}

// --- the menu --------------------------------------------------------------

void place_icon(Canvas &c, int i, int x, int y) {  // 20x16 round its middle
  switch (i) {
    case 0: tree(c, x, y + 20, 6); break;  // park
    case 1:  // a fish
      c.rect(x - 10, y - 8, 20, 16, C(0x1c5a9e)); fish(c, x + 1, y, 1, 1); c.rect(x + 7, y - 5, 2, 2, WHITE);
      break;
    case 2:  // basket of apples
      for (int k = -1; k <= 1; k++) c.oval(x + k * 5, y - 2, 3, 3, k ? RED : C(0x8fd14f));
      c.rect(x - 9, y + 1, 19, 7, PALE); c.rect(x - 9, y + 3, 19, 1, WOOD);
      break;
    case 3:  // clapper board
      c.rect(x - 9, y - 2, 19, 10, INK); c.rect(x - 9, y - 8, 19, 5, WHITE);
      for (int k = 0; k < 4; k++) c.rect(x - 7 + k * 5, y - 8, 2, 5, INK);
      break;
    case 4:  // temple front
      tri(c, x, y - 3, 11, 5, STONE);
      for (int k = -1; k <= 1; k++) c.rect(x + k * 6 - 1, y - 2, 3, 8, WHITE);
      c.rect(x - 10, y + 6, 21, 2, STONE);
      break;
    case 5: flower(c, x, y - 1, 6, C(0xff6fa8)); c.rect(x - 1, y + 5, 2, 4, C(0x4fae4a)); break;
    case 6:  // pin and ball
      c.oval(x - 4, y + 2, 4, 5, WHITE); c.oval(x - 4, y - 5, 2, 3, WHITE); c.rect(x - 7, y - 2, 7, 2, RED);
      c.oval(x + 5, y + 3, 5, 5, C(0x3a4a8a)); c.rect(x + 4, y + 1, 1, 1, WHITE); c.rect(x + 7, y + 1, 1, 1, WHITE);
      break;
    case 7:  // fire
      tri(c, x, y + 6, 6, 14, RED); tri(c, x, y + 6, 3, 8, YELLOW); c.rect(x - 9, y + 6, 19, 2, WOOD);
      break;
    case 8:  // mountain with a flag
      tri(c, x - 2, y + 8, 11, 13, C(0x8a8f9e)); tri(c, x - 2, y - 2, 3, 3, WHITE); c.rect(x - 2, y - 9, 1, 5, WHITE); c.rect(x - 1, y - 9, 5, 3, RED);
      break;
    case 9: camera(c, x, y + 1); break;
    case 10:  // ringed planet
      c.oval(x, y, 6, 6, C(0xffa53b)); c.rect(x - 10, y, 21, 2, YELLOW); c.rect(x - 8, y - 6, 1, 1, WHITE); c.rect(x + 8, y + 5, 1, 1, WHITE);
      break;
    case 11:  // beach ball
      c.oval(x, y, 8, 8, WHITE); c.rect(x - 2, y - 8, 5, 17, RED); c.oval(x, y, 2, 2, YELLOW);
      break;
    case 12:  // mask and snorkel
      c.oval(x - 2, y + 1, 7, 5, INK); c.oval(x - 2, y + 1, 5, 3, C(0x8fd3f4)); c.rect(x - 2, y - 2, 1, 7, INK);
      c.rect(x + 7, y - 8, 2, 13, YELLOW);
      break;
    case 13:  // saxophone
      c.rect(x - 1, y - 8, 3, 13, YELLOW); c.oval(x + 3, y + 4, 5, 4, YELLOW); c.oval(x + 5, y + 1, 3, 2, C(0xb98a2a)); c.rect(x - 5, y - 8, 5, 2, YELLOW);
      break;
    case 14:  // snowboard
      line(c, x - 9, y + 6, x + 7, y - 6, RED, 4); c.rect(x - 8, y - 6, 2, 2, WHITE); c.rect(x + 6, y + 4, 2, 2, WHITE); c.rect(x - 1, y - 8, 1, 1, WHITE);
      break;
    case 15:  // balloon
      c.oval(x, y - 3, 7, 7, RED); c.oval(x, y - 3, 3, 7, YELLOW); c.rect(x - 3, y + 6, 7, 4, PALE);
      break;
    case 16:  // slice of pizza
      for (int k = 0; k < 13; k++) c.rect(x - 8 + k * 8 / 13, y - 5 + k, 17 - k * 16 / 13, 1, YELLOW);
      c.rect(x - 9, y - 8, 19, 3, PALE); c.oval(x - 2, y - 2, 2, 2, RED); c.oval(x + 3, y, 1, 1, RED);
      break;
    case 17: souvenir(c, 0, x, y + 7); break;  // the tower
    case 18: souvenir(c, 4, x - 1, y + 6); break;  // the cat that waves
    case 19:  // fan
      for (int k = -4; k <= 4; k++) line(c, x, y + 6, x + k * 3, y - 7 + std::abs(k), k % 2 ? RED : C(0xff9a35), 2);
      break;
    case 20: palm(c, x - 4, y + 8, 13, 0); break;
    case 21: souvenir(c, 5, x, y + 5); break;  // a pyramid
    case 22:  // white house, blue dome
      c.rect(x - 8, y, 17, 8, WHITE); c.oval(x, y - 1, 6, 6, C(0x2f6fd0)); c.rect(x - 8, y, 17, 1, WHITE); c.rect(x, y - 10, 1, 4, WHITE); c.rect(x - 2, y + 3, 4, 5, C(0x2f6fd0));
      break;
    default:  // a llama
      c.rect(x - 6, y, 12, 6, C(0xf0e0c0)); c.rect(x + 3, y - 8, 4, 9, C(0xf0e0c0)); c.rect(x + 7, y - 7, 2, 3, C(0xf0e0c0));
      c.rect(x + 3, y - 10, 1, 2, WOOD); c.rect(x + 6, y - 10, 1, 2, WOOD); c.rect(x + 5, y - 6, 1, 1, INK);
      for (int k : {-6, -3, 2, 5}) c.rect(x + k, y + 5, 2, 4, PALE);
      break;
  }
}
void lock_icon(Canvas &c, int x, int y, uint16_t col, uint16_t back) {
  c.oval(x, y - 2, 4, 5, col); c.oval(x, y - 2, 2, 3, back);
  c.rect(x - 6, y - 1, 13, 9, col); c.rect(x, y + 2, 1, 3, back);
}

void menu_draw(Canvas &c, const Game &g) {
  const activity::State &st = g.activity;
  c.rect(0, 0, W, H, C(0x171d3d));
  for (int i = 0; i <= activity::PLACES; i++) {
    const int x = (i % COLS) * CW, y = (i / COLS) * CH + 1;
    const bool arrow = i == activity::PLACES, shut = !arrow && !activity::open(g, i), at = i == st.sel;
    const uint16_t tile = shut ? C(0x222a4e) : C(0x3b477d);
    if (at) c.rect(x + 1, y, CW - 2, CH - 1, YELLOW);
    c.rect(x + 3, y + 2, CW - 6, CH - 5, tile);
    const int cx = x + CW / 2, cy = y + CH / 2 - 1;
    Canvas in = c;  // the picture stays in its tile
    in.x0 = x + 3, in.y0 = y + 2, in.x1 = x + CW - 3, in.y1 = y + CH - 3;
    if (arrow) back_arrow(in, cx, cy);
    else if (shut) lock_icon(in, cx, cy, C(0x6a74a8), tile);
    else place_icon(in, i, cx, cy);
  }
  c.rect(0, 112, W, H - 112, NAVY);
  if (st.sel >= activity::PLACES) return;
  if (activity::open(g, st.sel)) {
    const char *name = activity::info(activity::PLACE[st.sel]).name;
    const int w = int(std::strlen(name)) * 12;
    text(c, name, W / 2 - w / 2, 116, WHITE);
    return;
  }
  char more[20] = "when grown";
  const int n = activity::wait(g, st.sel);
  if (n > 0) std::snprintf(more, sizeof more, "%d %s", n, n == 1 ? "outing" : "outings");
  const int w = int(std::strlen(more)) * 12 + 20;
  lock_icon(c, W / 2 - w / 2 + 6, 123, C(0x9aa4d8), NAVY);
  text(c, more, W / 2 - w / 2 + 20, 116, C(0x9aa4d8));
}

// --- the places ------------------------------------------------------------

// a: -1 at rest, else how far through what A does, 0 to 1
void place_draw_one(Canvas &c, const Game &g, int i, float a) {
  const float t = g.t;
  const bool act = a >= 0;
  const int beat = int(t * 4);
  const float hop = act ? std::sin(a * 3.1416f) : 0.f;
  auto him = [&](int x, int y, Face face = Face::Smile, bool moving = false, int gap = 34) {
    if (g.activity.along) companion(c, g, x, y, moving || act, gap);
    creature(c, kin(g), x, y, false, moving || act, act, t, 1, face, me(g));
    dress(c, kin(g), x, y, stage(g), false, g.form);
    wear_all(c, g, x, y, false);
  };
  switch (i) {
    case 0: {  // a walk in the park
      day_sky(c, t);
      c.oval(40, 96, 80, 24, C(0x86c765)); c.oval(200, 98, 90, 30, C(0x79bd5c));
      c.rect(0, 92, W, H - 92, C(0x69b84a));
      c.rect(0, 108, W, 16, C(0xe3cf9a));
      tree(c, 26, 96, 18); tree(c, 216, 100, 15);
      c.oval(176, 98, 30, 8, C(0x5fb3d8));
      const int dx = 176 + int(std::sin(t) * 14);
      c.oval(dx, 95, 5, 3, WHITE); c.oval(dx + 4, 91, 3, 3, WHITE); c.rect(dx + 7, 91, 3, 2, C(0xff9a35)); c.rect(dx + 4, 90, 1, 1, INK);
      for (int k = 0; k < 6; k++) flower(c, 14 + k * 44, 128 - (k % 2) * 3, 3, k % 2 ? C(0xff6fa8) : YELLOW);
      him(92 + int(std::sin(t * 1.5f) * 6), 110, Face::Smile, true);
      const int bx = act ? 92 + int(std::cos(a * 6.28f) * 26) : 130 + int(std::sin(t * 2) * 8), by = act ? 96 + int(std::sin(a * 6.28f) * 14) : 66 + int(std::sin(t * 5) * 5);
      const int flap = beat % 2 ? 4 : 2;
      c.oval(bx - flap, by, flap, 3, C(0xff9a35)); c.oval(bx + flap, by, flap, 3, C(0xff9a35)); c.rect(bx, by - 3, 1, 7, INK);
      break;
    }
    case 1: {  // the aquarium
      static constexpr uint32_t SEA[4] = {0x3fa8e0, 0x2a8fd6, 0x1c70b4, 0x145890};
      c.rect(0, 0, W, H, C(0x0c1430));
      bands(c, 18, 94, SEA, 4);
      for (int k = 0; k < 9; k++) {
        const int x = 14 + k * 28, high = 14 + (k * 7) % 20, s = int(std::sin(t * 2 + k) * 3);
        line(c, x, 94, x + s, 94 - high, k % 2 ? C(0x3fa850) : C(0x2f8f62), 3);
        c.oval(x + 12, 93, 7, 4, k % 3 ? C(0xe0675a) : C(0xc96fd0));
      }
      for (int k = 0; k < 4; k++) {
        const int dir = k % 2 ? -1 : 1, run = int(t * (12 + k * 5) + k * 90) % (W + 40) - 20;
        fish(c, dir > 0 ? run : W - run, 30 + k * 14, k % 4, dir);
      }
      for (int k = 0; k < 8; k++) c.oval(40 + k * 23, 90 - int(t * 14 + k * 31) % 70, 1 + k % 2, 1 + k % 2, C(0xbfeaff));
      for (int x : {0, 78, 158, 234}) c.rect(x, 18, 6, 76, C(0x2a3358));
      c.rect(0, 13, W, 5, C(0x2a3358)); c.rect(0, 94, W, 5, C(0x4a5488));
      if (act) {  // he taps, and a big one comes to look
        const int x = 230 - int(a * 90);
        fish(c, x, 56, 2, -1); c.oval(x, 56, 16, 9, C(0x5c9a72)); c.rect(x - 10, 52, 3, 3, INK);
        for (int r : {6, 11}) { const int w = r + int(a * 5); c.rect(112 - w, 70 - w / 2, 3, 1, WHITE); c.rect(112 + w, 70 - w / 2, 3, 1, WHITE); c.rect(112 - w, 70 + w / 2, 3, 1, WHITE); c.rect(112 + w, 70 + w / 2, 3, 1, WHITE); }
      }
      him(92, 108, act ? Face::Wow : Face::Smile);
      break;
    }
    case 2: {  // the farmers' market
      day_sky(c, t);
      c.rect(0, 92, W, H - 92, C(0xcbb892));
      for (int k = 0; k < 10; k++) c.rect(k * 26 + (k % 2) * 7, 100 + (k % 3) * 11, 12, 2, C(0xb8a47c));
      for (int x : {118, 226}) c.rect(x, 34, 4, 66, WOOD);
      awning(c, 112, 24, 124, RED, WHITE);
      c.rect(116, 72, 118, 28, PALE); c.rect(116, 72, 118, 4, DARK);
      for (int k = 0; k < 3; k++) c.rect(120 + k * 38, 60, 34, 12, WOOD);
      for (int k = 0; k < 4; k++) { apple(c, 126 + k * 8, 58); c.rect(160 + k * 8, 56, 4, 10, C(0xff8a3c)); c.rect(160 + k * 8, 52, 4, 4, C(0x4fae4a)); }
      for (int k = 0; k < 2; k++) { c.oval(205 + k * 17, 56, 8, 7, C(0xff9a35)); c.rect(204 + k * 17, 47, 3, 4, C(0x4f7a3a)); }
      for (int k = 0; k < 3; k++) c.oval(134 + k * 34, 86, 12, 5, C(0xd9a05a));
      tree(c, 20, 94, 13);
      him(78, 106);
      c.rect(94, 106, 18, 11, PALE); c.rect(94, 109, 18, 1, WOOD); c.rect(97, 100, 12, 2, WOOD);
      if (act) apple(c, 160 - int(a * 57), 56 + int(a * 46) - int(hop * 24));
      else c.oval(100, 105, 3, 3, RED);
      break;
    }
    case 3: {  // the cinema
      c.rect(0, 0, W, H, C(0x120f26));
      c.rect(34, 18, 172, 62, C(0x8fd3f4));
      Canvas film = c;
      film.x0 = 34, film.y0 = 18, film.x1 = 206, film.y1 = 80;
      film.oval(176, 32, 7, 7, YELLOW);
      film.rect(34, 58, 172, 22, C(0x2a7fc0));
      for (int k = 0; k < 8; k++) film.rect(34 + (k * 27 + beat * 5) % 172, 62 + (k % 3) * 6, 10, 1, C(0xbfeaff));
      const int bx = 30 + int(std::fmod(t * 14, 190.f));
      boat(film, bx, 55, 18, 1);
      if (act) { film.oval(bx + 40, 58, 12, 16, C(0x44506a)); film.oval(bx + 44, 50, 2, 2, WHITE); for (int k = -1; k <= 1; k++) film.rect(bx + 38 + k * 6, 36 - int(hop * 6), 2, 6, WHITE); }  // a whale!
      for (int x : {0, 214}) for (int k = 0; k < 4; k++) c.rect(x + k * 7, 14, 6, 80, k % 2 ? C(0x8a2030) : C(0xb0303c));
      for (int k = 0; k < 6; k++) c.oval(20 + k * 42, 98, 15, 8, C(0x5a2030));
      him(108, 104, act ? Face::Wow : Face::Smile);
      c.rect(128, 104, 14, 14, WHITE); for (int k = 0; k < 3; k++) c.rect(130 + k * 5, 104, 2, 14, RED);
      for (int k = 0; k < 5; k++) c.oval(129 + k * 3, 102 - k % 2 * 2, 2, 2, C(0xfff3b0));
      if (act) for (int k = 0; k < 7; k++) c.oval(135 + (k - 3) * 9, 100 - int(hop * (14 + k % 3 * 8)), 2, 2, C(0xfff3b0));
      for (int k = 0; k < 6; k++) { c.oval(12 + k * 44, 128, 19, 12, C(0x8a2434)); c.rect(12 + k * 44 - 19, 128, 39, 7, C(0x8a2434)); }
      break;
    }
    case 4: {  // the museum
      c.rect(0, 0, W, 94, C(0xd8c8b4)); c.rect(0, 94, W, H - 94, C(0x8a6a50));
      for (int k = 0; k < 9; k++) c.rect(k * 30, 94, 1, H - 94, C(0x74563e));
      c.rect(0, 90, W, 4, C(0xb09a80));
      c.rect(16, 24, 54, 40, C(0xe0a92e)); c.rect(20, 28, 46, 32, C(0x7ec8f2));
      Canvas paint = c;  // the hill stays in its frame
      paint.x0 = 20, paint.y0 = 28, paint.x1 = 66, paint.y1 = 60;
      paint.oval(54, 38, 6, 6, YELLOW); paint.oval(34, 60, 20, 12, C(0x4fae4a));
      const uint16_t bone = C(0xfff4dc), shade = C(0xb09a80);
      c.rect(124, 82, 100, 10, STONE); c.rect(128, 78, 92, 4, shade);
      const int nod = act ? int(hop * 8) : 0;
      line(c, 140, 62, 196, 58, bone, 4);
      line(c, 196, 58, 210, 38 + nod, bone, 4);
      c.oval(211, 34 + nod, 11, 8, bone); c.rect(214, 39 + nod + (act ? int(hop * 4) : 0), 10, 3, bone); c.oval(209, 32 + nod, 2, 2, INK);
      line(c, 140, 62, 116, 74, bone, 3);
      for (int k = 0; k < 5; k++) line(c, 154 + k * 9, 61, 150 + k * 9, 73, bone, 2);
      for (int x : {160, 186}) { line(c, x, 62, x - 5, 78, bone, 3); c.rect(x - 8, 76, 7, 3, bone); }
      for (int x : {96, 232}) { c.rect(x, 14, 8, 78, C(0xf0e6d6)); c.rect(x - 2, 14, 12, 4, shade); }
      him(62, 106, act ? Face::Wow : Face::Smile);
      for (int x = 104; x < W; x += 44) { c.rect(x, 104, 4, 18, C(0xe0a92e)); c.oval(x + 2, 103, 3, 3, C(0xffd76a)); }
      for (int x = 104; x + 44 < W; x += 44) for (int k = 0; k <= 44; k++) c.rect(x + k, 106 + int(std::sin(k * 3.1416f / 44) * 6), 1, 2, RED);
      if (act) sparkle(c, 212, 20 + nod);
      break;
    }
    case 5: {  // the botanical garden, under glass
      c.rect(0, 0, W, 94, C(0xd8f4e8)); c.rect(0, 94, W, H - 94, C(0x8a6a50));
      const uint16_t frame = C(0x9ac4b4);
      for (int x = 0; x <= W; x += 40) c.rect(x - 1, 34, 2, 60, frame);
      for (int x = 20; x < W; x += 40) for (int k = -20; k <= 20; k++) c.rect(x + k, 34 - int(std::sqrt(400.f - k * k)), 1, 2, frame);
      c.rect(0, 60, W, 2, frame);
      for (int x : {18, 222}) for (int k = -2; k <= 2; k++) {
        line(c, x, 100, x + k * 12, 52 + std::abs(k) * 10, C(0x2f8f45), 3);
        c.oval(x + k * 12, 52 + std::abs(k) * 10, 7, 11, k % 2 ? C(0x3fa850) : C(0x5ac25a));
      }
      c.rect(52, 66, 10, 30, C(0x2f8f62)); c.rect(44, 70, 6, 12, C(0x2f8f62)); c.rect(44, 78, 12, 5, C(0x2f8f62)); c.rect(52, 62, 10, 6, C(0xff6fa8));
      c.rect(48, 92, 18, 10, C(0xc96a3a));
      c.oval(176, 106, 34, 9, C(0x5fb3d8));
      for (int k : {-16, 8}) { c.oval(176 + k, 106, 9, 3, C(0x3fa850)); flower(c, 178 + k, 103, 3, C(0xffb7d0)); }
      const int open = act ? 5 + int(hop * 8) : 7;
      c.rect(133, 76, 3, 30, C(0x2f8f45)); c.oval(128, 92, 6, 3, C(0x3fa850));
      flower(c, 134, 72, open, C(0xe8483b));
      him(100, 108, act ? Face::Wow : Face::Smile);
      if (act) { sparkle(c, 134, 56); heart(c, 100, 72 - int(a * 12)); }
      break;
    }
    case 6: {  // bowling
      c.rect(0, 0, W, 94, C(0x2a2458)); c.rect(0, 94, W, H - 94, C(0x4a3878));
      for (int k = 0; k < 6; k++) c.oval(20 + k * 40, 28, 4, 4, (beat + k) % 3 == 0 ? YELLOW : (beat + k) % 3 == 1 ? C(0xff6fa8) : C(0x4fd0e0));
      c.rect(150, 42, 82, 30, INK); c.rect(154, 46, 74, 22, C(0x143868));
      for (int k = 0; k < 5; k++) c.rect(158 + k * 14, 50, 10, 14, k < g.activity.hits % 6 ? YELLOW : C(0x2a4a88));
      c.rect(0, 96, W, 30, C(0xe0b070)); c.rect(0, 96, W, 2, WOOD); c.rect(0, 124, W, 2, WOOD);
      for (int k = 0; k < 8; k++) c.rect(40 + k * 24, 118, 5, 2, WOOD);
      const float roll = act ? std::min(1.f, a * 1.5f) : 0.f;
      const bool crash = act && a > .65f;
      for (int k = 0; k < 6; k++) {
        const int x = 188 + (k % 3) * 14 + (k / 3) * 7, y = 100 + (k / 3) * 9;
        if (crash) { const float f = (a - .65f) / .35f; c.rect(x + int(f * (k * 4 + 4)), y - int(f * (24 - k * 5)), 12, 4, WHITE); c.rect(x + 4 + int(f * (k * 4 + 4)), y - int(f * (24 - k * 5)), 2, 4, RED); }
        else { c.oval(x, y + 5, 4, 7, WHITE); c.oval(x, y - 5, 2, 4, WHITE); c.rect(x - 2, y - 2, 5, 2, RED); }
      }
      const int bx = act ? 90 + int(roll * 100) : 90, by = act ? 112 - int(roll * 4) : 108;
      c.oval(bx, by, 8, 8, C(0x3a4a8a)); c.rect(bx - 2 + beat % 2 * int(act) * 3, by - 4, 2, 2, WHITE); c.rect(bx + 2, by - 3, 2, 2, WHITE);
      him(58, 106, crash ? Face::Wow : Face::Smile);
      break;
    }
    case 7: {  // a campfire
      static constexpr uint32_t DUSK[3] = {0x0e1434, 0x1b2248, 0x2c2c58};
      bands(c, 0, 94, DUSK, 3);
      stars(c, t, 50, 30);
      c.oval(206, 28, 9, 9, C(0xfff3c4)); c.oval(210, 25, 8, 8, C(0x0e1434));
      for (int k = 0; k < 8; k++) pine(c, 8 + k * 34, 96, 30 + (k % 3) * 8, C(0x10302c));
      c.rect(0, 92, W, H - 92, C(0x24402e));
      tri(c, 42, 104, 34, 46, C(0xe06a3b)); tri(c, 42, 104, 10, 26, C(0x5a2a1a)); line(c, 42, 58, 42, 54, WOOD, 2);
      c.oval(150, 112, 40, 10, C(0x4a4030));
      line(c, 136, 116, 164, 106, WOOD, 5); line(c, 136, 106, 164, 116, DARK, 5);
      const int f = beat % 2 * 3 + (act ? int(hop * 10) : 0);
      tri(c, 150, 112, 12, 24 + f, RED); tri(c, 147 + beat % 3, 112, 8, 18 + f, C(0xff9a35)); tri(c, 150, 112, 4, 10 + f / 2, YELLOW);
      for (int k = 0; k < 5; k++) c.rect(144 + (k * 11 + beat * 3) % 16, 86 - (k * 13 + int(t * 20)) % 40, 1, 2, YELLOW);
      him(100, 106, act && a > .5f ? Face::Wow : Face::Smile);
      line(c, 112, 106, 140, 94 - int(hop * 6), WOOD, 2);
      c.oval(142, 93 - int(hop * 6), 4, 3, act ? C(0xd9a05a) : WHITE);
      if (act && a > .6f) heart(c, 100, 76);
      break;
    }
    case 8: {  // a hike up the hill
      day_sky(c, t);
      tri(c, 60, 94, 80, 56, C(0x9aa4b8)); tri(c, 60, 52, 20, 14, WHITE);
      tri(c, 176, 94, 84, 72, C(0x80889e)); tri(c, 176, 40, 22, 18, WHITE);
      c.rect(176, 12, 2, 12, DARK); const int wave = beat % 2; c.rect(178, 13 + wave, 14, 8, RED);
      c.rect(0, 90, W, H - 90, C(0x69b84a));
      for (int k = 0; k < 20; k++) c.rect(120 + k * 6 - (k % 4 < 2 ? 0 : 8), 128 - k * 2, 14, 4, C(0xe3cf9a));
      for (int k = 0; k < 5; k++) pine(c, 12 + k * 20 + (k > 2 ? 150 : 0), 104 + k % 2 * 8, 30, C(0x2f6f45));
      c.rect(148, 92, 3, 24, WOOD); c.rect(138, 90, 26, 10, PALE); line(c, 156, 92, 161, 95, DARK); line(c, 156, 98, 161, 95, DARK); c.rect(142, 95, 16, 1, DARK);
      c.rect(58, 96 - int(hop * 14), 14, 18, RED); c.rect(60, 92 - int(hop * 14), 10, 5, YELLOW);
      him(80, 108 - int(hop * 14), Face::Smile, true);
      line(c, 96, 100 - int(hop * 14), 102, 122 - int(hop * 14), WOOD, 2);
      if (act) sparkle(c, 184, 20);
      break;
    }
    case 9: {  // sightseeing
      day_sky(c, t);
      landmark(c, 3, 170, 94, 70, false, t);
      for (int k = 0; k < 4; k++) {
        const int x = 2 + k * 24, high = 30 + (k * 17) % 24;
        c.rect(x, 94 - high, 22, high, k % 2 ? C(0xe8b88a) : C(0xd9727a));
        tri(c, x + 11, 94 - high, 13, 8, C(0x8a4a3a));
        for (int r = 0; r < high / 14; r++) for (int j : {3, 13}) c.rect(x + j, 100 - high + r * 14, 6, 7, C(0x8fd3f4));
      }
      c.rect(0, 94, W, H - 94, C(0xd8d0c0)); c.rect(0, 114, W, H - 114, C(0x6a7088));
      for (int k = 0; k < 5; k++) c.rect((k * 60 + int(t * 20)) % 300 - 30, 124, 24, 2, WHITE);
      him(110, 104);
      camera(c, 124, 104);
      if (act && a < .35f) { c.oval(124, 103, 14, 14, WHITE); sparkle(c, 124, 88); }
      else if (act) {  // the picture comes out
        const int y = 100 - int((a - .35f) * 40);
        c.rect(138, y - 16, 30, 28, WHITE); c.rect(141, y - 13, 24, 18, C(0x8fd3f4)); c.rect(150, y - 9, 5, 14, C(0xd9b46a)); tri(c, 152, y - 9, 4, 4, C(0x5a6f80));
      }
      break;
    }
    case 10: {  // the planetarium
      c.rect(0, 0, W, H, C(0x080b1e));
      for (int x = 0; x < W; x += 2) { const float f = (x - 120) / 130.f; const int y = 13 + int(f * f * 66); c.rect(x, y, 2, 3, C(0x4a5488)); }
      stars(c, t, 78, 70);
      static constexpr int SX[7] = {30, 46, 62, 78, 96, 98, 80}, SY[7] = {60, 52, 54, 46, 44, 62, 60};
      for (int k = 0; k < 6; k++) line(c, SX[k], SY[k], SX[k + 1], SY[k + 1], C(0x3a70b0));
      line(c, SX[6], SY[6], SX[3], SY[3], C(0x3a70b0));
      for (int k = 0; k < 7; k++) c.oval(SX[k], SY[k], 2, 2, WHITE);
      c.oval(178, 48, 17, 17, C(0xffa53b)); c.rect(166, 40, 25, 4, C(0xffc97a)); c.rect(164, 53, 29, 3, C(0xd8803b));
      for (int k = -30; k <= 30; k++) c.rect(178 + k, 48 + k / 5 + (std::abs(k) < 16 ? 5 : 0), 1, 2, YELLOW);
      c.oval(132, 30, 5, 5, C(0x4f9ae0)); c.oval(134, 29, 2, 2, C(0x4fae4a));
      for (int k = 0; k < 6; k++) { c.oval(18 + k * 42, 118, 16, 11, C(0x3a2648)); c.rect(2 + k * 42, 118, 33, 17, C(0x3a2648)); }
      c.rect(148, 92, 14, 14, STONE); c.oval(155, 90, 9, 6, C(0x9aa4b8)); c.oval(160, 86, 3, 3, C(0xbfeaff));
      him(108, 104, act ? Face::Wow : Face::Smile);
      if (act) {  // a shooting star
        const int x = 20 + int(a * 190), y = 20 + int(a * 34);
        line(c, x - 24, y - 4, x, y, C(0x8fd3f4)); c.oval(x, y, 3, 3, WHITE); sparkle(c, x, y);
      }
      break;
    }
    case 11: {  // a pool party
      day_sky(c, t);
      for (int k = 0; k < 16; k++) c.rect(2 + k * 15, 20, 13, 5, k % 3 == 0 ? RED : k % 3 == 1 ? YELLOW : C(0x4fd0e0));
      c.rect(0, 70, W, 10, C(0xf0e4d0));
      c.rect(0, 80, W, H - 80, C(0x28c4d8)); c.rect(0, 80, W, 3, WHITE);
      for (int k = 0; k < 9; k++) c.rect((k * 42 + beat * 3) % W, 90 + (k % 4) * 11, 16, 2, C(0x88f0ff));
      c.rect(28, 40, 3, 34, STONE); tri(c, 29, 48, 24, 16, RED); tri(c, 29, 48, 8, 16, WHITE);
      for (int k = 0; k < 2; k++) { c.rect(190 + k * 20, 58, 10, 14, k ? C(0xff6fa8) : YELLOW); c.rect(197 + k * 20, 50, 2, 9, WHITE); }
      const int bob = int(std::sin(t * 3) * 2);
      him(100, 100 + bob, Face::Smile);
      c.oval(100, 110 + bob, 24, 8, C(0xff6fa8)); c.oval(100, 108 + bob, 13, 3, C(0x28c4d8));
      for (int k : {-16, 0, 16}) c.rect(100 + k, 115 + bob, 4, 3, WHITE);
      const int bx = act ? 172 - int(hop * 60) : 172, by = act ? 96 - int(hop * 44) : 96 + bob;
      c.oval(bx, by, 10, 10, WHITE); c.rect(bx - 3, by - 9, 6, 19, RED); c.oval(bx, by, 3, 3, YELLOW);
      if (act) for (int k = -3; k <= 3; k++) c.oval(176 + k * 7, 106 - int(hop * (14 - std::abs(k) * 3)), 2, 2, WHITE);
      break;
    }
    case 12: {  // snorkelling
      static constexpr uint32_t SEA[5] = {0x6fd8f0, 0x3fb8e4, 0x2a94d0, 0x1c72b4, 0x165a96};
      bands(c, 13, H, SEA, 5);
      for (int k = 0; k < 10; k++) c.rect((k * 31 + beat * 2) % W, 14 + k % 3 * 3, 18, 1, WHITE);
      c.oval(120, 140, 150, 18, C(0xe8d39a));
      for (int k = 0; k < 4; k++) {
        const int x = 16 + k * 66 + (k > 1 ? 20 : 0);
        const uint16_t col = k % 2 ? C(0xe0675a) : C(0xc96fd0);
        line(c, x, 128, x, 100, col, 4); line(c, x, 114, x - 10, 102, col, 3); line(c, x, 110, x + 11, 94, col, 3);
        for (int d : {-10, 0, 11}) c.oval(x + d, d ? (d < 0 ? 101 : 93) : 98, 3, 3, col);
      }
      for (int k = 0; k < 3; k++) { const int x = W - int(t * (16 + k * 6) + k * 100) % (W + 40) + 20; fish(c, x, 38 + k * 22, (k + 1) % 4, -1); }
      const int x = 88 + (act ? int(hop * 50) : 0), y = 74 + int(std::sin(t * 2.5f) * 5) + (act ? int(hop * 26) : 0);
      him(x, y, Face::Smile, true);
      c.rect(x - 9, y - 6, 19, 9, INK); c.rect(x - 7, y - 4, 7, 5, C(0xbfeaff)); c.rect(x + 2, y - 4, 7, 5, C(0xbfeaff)); c.rect(x - 4, y - 2, 2, 2, INK); c.rect(x + 4, y - 2, 2, 2, INK);
      c.rect(x + 12, y - 20, 3, 22, YELLOW); c.rect(x + 7, y + 1, 7, 3, YELLOW); c.rect(x + 11, y - 22, 5, 3, RED);
      for (int k = 0; k < 4; k++) c.oval(x + 13 + k % 2 * 3, y - 26 - int(t * 18 + k * 12) % 34, 2, 2, C(0xdff6ff));
      if (act) { tri(c, 176, 128, 8, 8, C(0xff9a35)); flower(c, 176, 120, 8, C(0xff9a35)); sparkle(c, 176, 104); }
      break;
    }
    case 13: {  // a jazz club
      c.rect(0, 0, W, H, C(0x181028));
      for (int x = 0; x < W; x += 14) c.rect(x, 13, 7, 80, C(0x2a1438));
      for (int y = 14; y < 112; y++) { const int w = 10 + (y - 14) * 46 / 98; c.rect(102 - w, y, w * 2, 1, C(0x3a2450)); }
      c.rect(0, 108, W, H - 108, C(0x6a4632)); c.rect(0, 108, W, 2, C(0x9a6a42));
      c.oval(102, 112, 56, 6, C(0x8a6242));
      for (int y : {58, 90}) c.oval(194, y + (y > 70 ? 6 : 0), y > 70 ? 19 : 13, y > 70 ? 22 : 15, C(0xb0622a));  // the double bass
      c.rect(191, 22, 6, 42, DARK); c.oval(194, 20, 5, 5, DARK); c.rect(193, 40, 1, 64, YELLOW); c.rect(196, 40, 1, 64, YELLOW); c.rect(193, 112, 3, 10, INK);
      const int sway = int(std::sin(t * (act ? 12 : 3)) * (act ? 5 : 2));
      him(100 + sway, 102);
      c.rect(116 + sway, 92, 4, 20, YELLOW); c.oval(124 + sway, 110, 8, 6, YELLOW); c.oval(127 + sway, 106, 5, 3, C(0xb98a2a)); c.rect(108 + sway, 92, 9, 3, YELLOW);
      for (int k = 0; k < (act ? 7 : 3); k++) note(c, 134 + k % 4 * 12, 76 - int(t * 14 + k * 17) % 48, k % 3 == 0 ? YELLOW : k % 3 == 1 ? C(0xff6fa8) : C(0x4fd0e0));
      c.rect(24, 96, 34, 4, PALE); c.rect(39, 100, 4, 18, DARK); c.rect(30, 86, 6, 10, C(0xbfe6f7)); c.rect(46, 88, 4, 8, WHITE); c.oval(48, 85, 2, 3, beat % 2 ? YELLOW : C(0xff9a35));
      break;
    }
    case 14: {  // snowboarding
      day_sky(c, t);
      tri(c, 56, 94, 84, 60, C(0x9aa4c4)); tri(c, 56, 48, 20, 14, WHITE); tri(c, 190, 94, 90, 50, C(0xb4bcd8)); tri(c, 190, 58, 24, 14, WHITE);
      for (int x = 0; x < W; x += 4) c.rect(x, 78 + x / 8, 4, H, WHITE);
      for (int x = 0; x < W; x += 4) c.rect(x, 82 + x / 8, 4, 2, C(0xd4e4f4));
      pine(c, 24, 86, 32, C(0x2f6f62)); pine(c, 206, 106, 38, C(0x2f6f62)); pine(c, 226, 112, 28, C(0x3f7f6a));
      const int y = 98 - int(hop * 34), x = 104 + int(std::sin(t * 1.6f) * 8);
      line(c, x - 22, y + 11, x + 22, y + 17, RED, 4); c.rect(x - 24, y + 9, 4, 4, RED); c.rect(x + 22, y + 15, 4, 3, RED);
      him(x, y, act ? Face::Wow : Face::Smile);
      c.rect(x - 9, y - 7, 19, 4, INK); c.rect(x - 7, y - 6, 6, 2, C(0xff9a35)); c.rect(x + 2, y - 6, 6, 2, C(0xff9a35));
      for (int k = 0; k < 8; k++) c.oval(x - 26 - k * 6, y + 12 + (k * 5 + beat) % 9 - 4, 2, 2, C(0xd4e4f4));
      for (int k = 0; k < 20; k++) c.rect((k * 47 + beat * 5) % W, 14 + (k * 23 + beat * 9) % 110, 2, 2, WHITE);
      break;
    }
    case 15: {  // a balloon ride
      day_sky(c, t);
      c.oval(40, 140, 90, 26, C(0x79bd5c)); c.oval(190, 146, 110, 28, C(0x69b84a));
      c.rect(0, 130, W, H - 130, C(0x69b84a));
      for (int k = 0; k < 7; k++) c.rect(14 + k * 34, 122 + k % 3 * 4, 8, 6, k % 2 ? C(0xe8b88a) : WHITE), tri(c, 18 + k * 34, 122 + k % 3 * 4, 6, 5, RED);
      const int up = int(std::sin(t * 1.4f) * 3) - (act ? int(hop * 14) : 0), x = 118;
      c.oval(x, 40 + up, 30, 27, RED); c.oval(x, 40 + up, 19, 27, YELLOW); c.oval(x, 40 + up, 7, 27, RED);
      for (int k = 0; k < 8; k++) c.rect(x - 22 + k * 3, 64 + up + k, 44 - k * 6, 1, RED);
      line(c, x - 16, 68 + up, x - 16, 92 + up, DARK); line(c, x + 16, 68 + up, x + 16, 92 + up, DARK);
      if (act) { tri(c, x, 78 + up, 5, 14, C(0xff9a35)); tri(c, x, 78 + up, 3, 8, YELLOW); }
      c.rect(x - 4, 78 + up, 9, 3, STONE);
      him(x + (g.activity.along ? 9 : 0), 94 + up, Face::Smile, false, 18);  // both in the basket
      c.rect(x - 20, 98 + up, 41, 20, PALE); c.rect(x - 22, 96 + up, 45, 4, WOOD);
      for (int k = 0; k < 4; k++) c.rect(x - 16 + k * 10, 100 + up, 2, 18, WOOD);
      for (int k = 0; k < 2; k++) { const int bx = int(t * 11 + k * 40) % 280 - 20, f = beat % 2 * 2; line(c, bx, 30 + k * 10 - f, bx + 4, 32 + k * 10, INK); line(c, bx + 4, 32 + k * 10, bx + 8, 30 + k * 10 - f, INK); }
      break;
    }
    case 16: {  // Italy
      day_sky(c, t);
      c.oval(200, 96, 70, 22, C(0x86c765));
      landmark(c, CITIES, 196, 96, 72, false, t);
      landmark(c, 1, 44, 94, 58, false, t);
      c.rect(0, 94, W, H - 94, C(0xe6dcc6));
      for (int k = 0; k < 10; k++) c.rect(k * 26 + k % 2 * 8, 104 + k % 3 * 10, 14, 2, C(0xd0c4a8));
      him(100, 100, act && a > .4f ? Face::Wow : Face::Smile);
      c.rect(112, 108, 54, 6, WHITE);
      for (int k = 0; k < 54; k += 6) c.rect(112 + k, 108, 3, 6, RED);
      c.rect(136, 114, 5, 18, DARK);
      c.oval(138, 106, 18, 4, PALE); c.oval(138, 105, 15, 3, YELLOW);
      for (int k : {-8, 0, 8}) c.oval(138 + k, 105, 2, 1, RED);
      c.rect(158, 92, 5, 15, C(0x2f6f45)); c.rect(159, 87, 3, 6, C(0x2f6f45));
      if (act) { const int x = 132 - int(a * 30), y = 100 - int(hop * 10); tri(c, x, y + 4, 5, 9, YELLOW); c.rect(x - 2, y, 2, 2, RED); }
      break;
    }
    case 17: {  // France
      day_sky(c, t);
      landmark(c, 0, 178, 100, 84, false, t);
      for (int x : {16, 226}) tree(c, x, 98, 12);
      c.rect(0, 96, W, H - 96, C(0xcfc6b4)); c.rect(0, 96, W, 3, C(0x86c765));
      for (int k = 0; k < 9; k++) c.rect(k * 28 + k % 2 * 9, 108 + k % 3 * 8, 16, 1, C(0xb8ae9a));
      him(86, 104);
      c.oval(84, 90, 12, 4, C(0x2a2a48)); c.rect(83, 84, 3, 4, C(0x2a2a48));  // the beret
      c.oval(122, 104, 16, 4, WHITE); c.rect(120, 106, 4, 20, DARK); c.rect(112, 124, 20, 3, DARK);
      c.oval(118, 100, 6, 3, C(0xd9a05a)); c.rect(126, 96, 6, 7, C(0xbfe6f7));
      line(c, 66, 118, 78, 96, C(0xd9a05a), 5);
      if (act) for (int k = 0; k < 8; k++) sparkle(c, 178 + (k % 3 - 1) * (8 + k), 24 + k * 9 + int(a * 6) % 5);
      break;
    }
    case 18: {  // Japan
      day_sky(c, t);
      landmark(c, 4, 176, 100, 84, false, t);
      c.rect(0, 100, W, H - 100, C(0x9ccf7a));
      for (int k = 0; k < 6; k++) c.oval(24 + k * 20, 130 - k % 2 * 8, 8, 4, C(0xd0ccc0));
      c.rect(24, 58, 5, 50, RED); c.rect(76, 58, 5, 50, RED); c.rect(16, 54, 73, 6, RED); c.rect(20, 66, 65, 4, RED); c.rect(14, 51, 77, 4, INK);
      him(106, 110, act ? Face::Wow : Face::Smile);
      c.oval(140, 116, 9, 7, RED); c.rect(134, 109, 13, 3, INK); c.rect(134, 122, 13, 3, INK); c.oval(140, 116, 4, 4, C(0xfff3b0));
      for (int k = 0; k < (act ? 26 : 8); k++) {
        const int x = (k * 41 + beat * 4) % W, y = 14 + (k * 27 + int(t * 16)) % 112;
        c.rect(x, y, 3, 2, k % 2 ? C(0xffb7d0) : C(0xff8fb8));
      }
      break;
    }
    case 19: {  // Spain
      static constexpr uint32_t EVE[3] = {0x5aa0e0, 0xf0b07a, 0xffd08a};
      bands(c, 0, 94, EVE, 3);
      c.oval(122, 58, 18, 18, YELLOW);
      for (int k = 0; k < 6; k++) {
        const int x = (k < 3 ? 4 + k * 26 : 158 + (k - 3) * 26), high = 30 + (k * 19) % 22;
        c.rect(x, 94 - high, 24, high, k % 2 ? WHITE : C(0xffe8c0));
        c.rect(x - 2, 90 - high, 28, 5, C(0xd8603c));
        c.rect(x + 7, 78, 10, 16, C(0x2f6fa0)); c.oval(x + 12, 100 - high, 4, 4, C(0x2f6fa0)); flower(c, x + 5, 106 - high, 2, RED); flower(c, x + 19, 106 - high, 2, RED);
      }
      c.rect(0, 94, W, H - 94, C(0xd8945a));
      for (int x = 0; x < W; x += 24) c.rect(x, 94, 1, H - 94, C(0xb8743a));
      c.rect(0, 112, W, 1, C(0xb8743a));
      const int sway = act ? int(std::sin(a * 12.6f) * 7) : 0;
      him(96 + sway, 108 - int(std::abs(sway) / 2));
      flower(c, 86 + sway, 94 - std::abs(sway) / 2, 4, RED);
      for (int k = -4; k <= 4; k++) line(c, 120 + sway, 112, 120 + sway + k * 4, 94 + std::abs(k), k % 2 ? RED : INK, 2);
      guitar(c, 166, 110);
      for (int k = 0; k < (act ? 5 : 2); k++) note(c, 152 + k * 14, 70 - int(t * 10 + k * 13) % 30, k % 2 ? RED : NAVY);
      break;
    }
    case 20: {  // Hawaii
      day_sky(c, t);
      tri(c, 60, 78, 58, 42, C(0x4a7a52)); c.rect(52, 36, 17, 3, C(0x6a4632));
      for (int k = 0; k < 3; k++) c.oval(58 + k * 4, 30 - k * 7 - beat % 3, 5 + k, 3 + k, C(0xd8d8e0));
      c.oval(206, 30, 10, 10, YELLOW);
      c.rect(0, 76, W, 24, C(0x28b0d0));
      for (int k = 0; k < 9; k++) c.rect((k * 31 + beat * 4) % W, 80 + k % 4 * 5, 12, 2, WHITE);
      c.rect(0, 98, W, H - 98, C(0xf2d791));
      for (int x = 0; x < W; x += 8) c.oval(x, 98, 5, 2, WHITE);
      palm(c, 196, 116, 64, t);
      c.oval(34, 100, 8, 28, C(0xff6fa8)); c.rect(33, 74, 3, 52, YELLOW);
      const int sway = int(std::sin(t * (act ? 11 : 2.5f)) * (act ? 7 : 3));
      him(104 + sway, 108);
      for (int k = -5; k <= 5; k++) flower(c, 104 + sway + k * 2 + k / 2, 118 - k * k / 5, 2, k % 2 ? C(0xff6fa8) : YELLOW);
      for (int k = -6; k <= 6; k += 2) c.rect(104 + sway + k, 122, 1, 7 + (k + beat) % 3, C(0x4f9a4a));
      flower(c, 94 + sway, 94, 4, C(0xff6fa8));
      if (act) for (int k = 0; k < 3; k++) note(c, 130 + k * 16, 70 - int(a * 20) + k % 2 * 8, NAVY);
      break;
    }
    case 21: {  // Egypt
      day_sky(c, t);
      c.oval(40, 30, 11, 11, YELLOW);
      landmark(c, 5, 164, 96, 74, false, t);
      c.rect(0, 94, W, H - 94, C(0xf2d791));
      c.oval(40, 104, 60, 10, C(0xe8c878)); c.oval(190, 130, 80, 16, C(0xe8c878));
      const uint16_t camel = C(0xc9924e), nose = C(0xa8743a);
      const int nod = act ? int(hop * 6) : beat % 8 == 0;
      c.oval(40, 96, 22, 11, camel); c.oval(34, 86, 8, 8, camel);
      for (int x : {24, 32, 48, 56}) c.rect(x, 102, 4, 20, camel);
      line(c, 58, 94, 68, 76 + nod, camel, 6); c.oval(74, 75 + nod, 9, 6, camel); c.rect(68, 66 + nod, 3, 5, nose); c.rect(76, 73 + nod, 2, 2, INK); c.rect(80, 77 + nod, 4, 2, nose);
      c.rect(28, 90, 22, 10, RED); c.rect(28, 98, 22, 2, YELLOW);
      him(116, 110, act ? Face::Wow : Face::Smile);
      c.oval(116, 96, 13, 6, WHITE); c.rect(104, 96, 4, 16, WHITE); c.rect(126, 96, 4, 16, WHITE); c.rect(105, 97, 23, 2, RED);
      if (act) for (int k = 0; k < 24; k++) c.rect((k * 29 + int(a * 150)) % W, 100 + (k * 7) % 30, 3, 1, C(0xfff0b8));
      break;
    }
    case 22: {  // Greece
      day_sky(c, t);
      c.oval(206, 30, 9, 9, YELLOW);
      c.rect(0, 70, W, 30, C(0x1f6fc0));
      for (int k = 0; k < 8; k++) c.rect((k * 37 + beat * 2) % W, 74 + k % 4 * 6, 10, 1, C(0x8fd3f4));
      const int bx = act ? 240 - int(a * 130) : 206;
      boat(c, bx, 82, 14, -1); tri(c, bx, 78, 9, 22, WHITE);
      for (int k = 0; k < 3; k++) {
        const int x = 6 + k * 34, y = 96 - k * 14;
        c.rect(x, y - 24, 34, H - y, WHITE);
        if (k != 1) { c.oval(x + 17, y - 24, 13, 13, C(0x2f6fd0)); c.rect(x, y - 24, 34, 14, WHITE); c.rect(x + 17, y - 44, 1, 7, WHITE); c.rect(x + 14, y - 42, 7, 1, WHITE); }
        c.rect(x + 7, y - 14, 8, 11, C(0x2f6fd0)); c.oval(x + 25, y - 10, 4, 4, C(0x2f6fd0)); c.rect(x + 33, y - 24, 1, H - y, C(0xd0d8e8));
      }
      c.rect(0, 100, W, H - 100, C(0xe8e0d0));
      for (int x = 0; x < W; x += 30) c.rect(x + 6, 112 + (x / 30) % 2 * 9, 18, 2, C(0xcfc4ac));
      for (int k = 0; k < 14; k++) flower(c, 4 + k % 5 * 7, 98 - k * 2 % 23, 3, C(0xe0409a));
      c.rect(188, 72, 12, 44, C(0xf0e6d6)); c.rect(184, 68, 20, 5, C(0xd8ccb4)); c.rect(184, 116, 20, 5, C(0xd8ccb4));
      for (int k : {191, 196}) c.rect(k, 74, 1, 42, C(0xd8ccb4));
      him(132, 110);
      for (int s : {-1, 1}) for (int k = 0; k < 4; k++) c.oval(132 + s * (12 - k * 3), 98 - k * 2, 2, 2, C(0x5a9a3a));  // a crown of leaves
      if (act) sparkle(c, 194, 58);
      break;
    }
    default: {  // Machu Picchu
      day_sky(c, t);
      tri(c, 60, 96, 66, 46, C(0x4f8a5a)); tri(c, 152, 96, 50, 78, C(0x3f7a50)); tri(c, 152, 40, 16, 22, C(0x5a9a64)); tri(c, 220, 96, 60, 40, C(0x5a9a64));
      for (int k = 0; k < 3; k++) { c.oval(190 + k * 18 - int(t * 2) % 20, 48 + k * 3, 16, 5, WHITE); }
      c.rect(0, 94, W, H - 94, C(0x69b84a));
      for (int k = 0; k < 4; k++) {
        const int y = 88 + k * 12, x = 122 - k * 16;
        c.rect(x, y, W - x, 4, C(0x86c765)); c.rect(x, y + 4, W - x, 8, C(0xb0a890));
        for (int j = x + (k % 2) * 7; j < W; j += 14) c.rect(j, y + 4, 1, 8, C(0x8a826c));
      }
      for (int k = 0; k < 4; k++) { const int x = 138 + k * 24; c.rect(x, 74, 18, 14, C(0xc4bca4)); tri(c, x + 9, 74, 11, 9, C(0x9a927c)); c.rect(x + 6, 78, 6, 10, C(0x5a5446)); }
      const uint16_t wool = C(0xf4e8d0), dim = C(0xcdb890);
      const int nod = act ? -int(hop * 7) : 0;
      c.oval(46, 100, 18, 10, wool); for (int x : {32, 39, 53, 59}) c.rect(x, 106, 4, 18, dim);
      c.rect(56, 76 + nod, 8, 24 - nod, wool); c.oval(63, 74 + nod, 8, 6, wool); c.rect(57, 63 + nod, 3, 7, dim); c.rect(64, 63 + nod, 3, 7, dim); c.rect(65, 72 + nod, 2, 2, INK); c.rect(69, 76 + nod, 3, 2, dim);
      c.rect(36, 92, 20, 8, RED); c.rect(36, 95, 20, 2, YELLOW);
      him(100, 112);
      tri(c, 100, 98, 16, 8, RED); c.rect(86, 96, 29, 2, YELLOW); c.oval(100, 89, 2, 2, YELLOW);
      if (act) { heart(c, 78, 66 - int(a * 14)); }
      break;
    }
  }
}
}  // namespace

bool outing(Canvas &c, const Game &g) {  // false: not one of the places, draw it the plain way
  const activity::State &st = g.activity;
  if (st.menu) { menu_draw(c, g); return true; }
  int i = 0;
  while (i < activity::PLACES && activity::PLACE[i] != st.kind) i++;
  if (i == activity::PLACES) return false;
  place_draw_one(c, g, i, st.action_t > 0.f ? std::clamp(1.f - st.action_t / 0.6f, 0.f, 1.f) : -1.f);
  c.rect(0, 0, W, 13, NAVY);
  const char *nm = activity::info(st.kind).name;
  for (int j = 0; nm[j] && j < 20; j++)
    for (int col = 0; col < 5; col++)
      for (int row = 0; row < 7; row++)
        if (nm[j] >= 32 && nm[j] <= 126 && FONT[nm[j] - 32][col] >> row & 1) c.rect(8 + j * 6 + col, 3 + row, 1, 1, WHITE);
  return true;
}
}  // namespace draw
