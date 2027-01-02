// The decorations, a thing a day. Each `if (shown >= N)` is what day N put up.
#include <algorithm>

#include "draw.h"
#include "feast.h"

using namespace draw;

namespace {

constexpr uint16_t FIR = C(0x1f6e3c), STRAW = C(0xe0b85a), CARROT = C(0xff8a2a), PINK = C(0xff6fa8), BLUE = C(0x7ac3ef);

void bulbs(Canvas &c, int x0, int x1, int y, float t) {  // a sagging string of coloured lights
  static constexpr uint16_t ON[4] = {RED, YELLOW, BLUE, PINK};
  for (int x = x0, i = 0; x <= x1; x += 6, i++) {
    c.rect(x, y + (i & 1), 6, 1, DARK);
    c.rect(x + 1, y + 1 + (i & 1), 2, 2, ON[(i + int(t * 2)) % 4]);
  }
}

void bunting(Canvas &c, int x0, int x1, int y) {
  static constexpr uint16_t FLAG[3] = {RED, WHITE, YELLOW};
  c.rect(x0, y, x1 - x0, 1, DARK);
  for (int x = x0 + 1, i = 0; x + 5 <= x1; x += 7, i++)
    for (int k = 0; k < 3; k++) c.rect(x + k, y + 1 + k, 5 - k * 2, 1, FLAG[i % 3]);
}

void stocking(Canvas &c, int x, int y, uint16_t col) {
  c.rect(x, y, 5, 2, WHITE);
  c.rect(x, y + 2, 5, 8, col);
  c.rect(x + 3, y + 7, 5, 3, col);
}

void fir(Canvas &c, int x, int base, float t) {  // 40 high, with baubles and a star
  c.rect(x - 2, base - 6, 5, 6, WOOD);
  for (int k = 0; k < 3; k++)
    for (int i = 0; i < 12; i++) c.rect(x - i, base - 40 + k * 9 + i, i * 2 + 1, 1, FIR);
  for (int i = 0; i < 6; i++) c.rect(x - 7 + (i * 5) % 15, base - 30 + i * 4, 2, 2, (int(t * 3) + i) % 2 ? RED : YELLOW);
  c.oval(x, base - 42, 3, 3, YELLOW);
}

void balloon_bunch(Canvas &c, int x, int y, float t) {
  static constexpr uint16_t COL[3] = {RED, YELLOW, BLUE};
  for (int i = 0; i < 3; i++) {
    const int bx = x + i * 5 - 5, by = y + (i & 1) * 5 + int(t * 2 + i) % 2;
    c.rect(bx, by, 1, 106 - by - 2, PALE);
    c.oval(bx, by, 3, 4, COL[i]);
  }
}

void pumpkin(Canvas &c, int x, int base, int r, uint16_t glow) {
  c.oval(x, base - r + 1, r + 2, r, CARROT);
  c.rect(x - 1, base - 2 * r - 1, 3, 3, FIR);
  c.rect(x - r / 2 - 1, base - r - 2, 2, 2, glow); c.rect(x + r / 2, base - r - 2, 2, 2, glow); c.rect(x - r / 2, base - r + 2, r + 1, 2, glow);
}

void bat(Canvas &c, int x, int y, float t) {
  const int flap = int(t * 5 + x) % 2 * 2;
  c.rect(x - 1, y, 3, 3, DARK);
  c.rect(x - 6, y - 1 + flap, 5, 2, DARK); c.rect(x + 2, y - 1 + flap, 5, 2, DARK);
}

void web(Canvas &c, int x, int y, int d) {  // in a corner; d is the way it opens
  for (int i = 0; i < 12; i++) { c.rect(x + d * i, y, 1, 1, PALE); c.rect(x, y + i, 1, 1, PALE); c.rect(x + d * i, y + i, 1, 1, PALE); }
  for (int i = 0; i <= 7; i++) c.rect(x + d * i, y + 7 - i, 1, 1, PALE);
}

void ghost(Canvas &c, int x, int y, float t) {  // a sheet with two eyes; y is where its hem hangs
  const int bob = int(t * 2 + x) % 3;
  c.oval(x, y - 13 + bob, 6, 6, WHITE);
  c.rect(x - 6, y - 13 + bob, 13, 11, WHITE);
  for (int i = 0; i < 3; i++) c.oval(x - 4 + i * 4, y - 2 + bob, 2, 2, WHITE);
  c.rect(x - 3, y - 14 + bob, 2, 3, DARK); c.rect(x + 2, y - 14 + bob, 2, 3, DARK);
}

void painted_egg(Canvas &c, int x, int y, int r, int k) {
  const uint16_t col = k % 3 == 0 ? PINK : k % 3 == 1 ? YELLOW : BLUE;
  c.oval(x, y, r, r + 1, col);
  c.rect(x - r, y, r * 2 + 1, 1, WHITE);
}

void blossom(Canvas &c, int x, int y, int n) {
  for (int i = 0; i < n; i++) c.oval(x - 9 + (i * 7) % 19, y - 7 + (i * 5) % 15, 2, 2, i % 3 ? PINK : WHITE);
}

void branches(Canvas &c, int x, int base, int h) {  // a bare little tree
  c.rect(x - 1, base - h, 3, h, WOOD);
  for (int i = 0; i < 9; i++) { c.rect(x - i - 1, base - h + 12 - i, 2, 1, WOOD); c.rect(x + i, base - h + 17 - i, 2, 1, WOOD); }
}

// Each feast in one small sign, round (x, y): for the lighthouse, the town and the cards.
void emblem(Canvas &c, Feast which, int x, int y) {
  switch (which) {
    case Feast::Christmas:
      for (int i = 0; i < 9; i++) c.rect(x - i / 2, y - 5 + i, i / 2 * 2 + 1, 1, FIR);
      c.rect(x, y + 4, 1, 2, WOOD); c.rect(x, y - 7, 1, 2, YELLOW);
      break;
    case Feast::Nicholas: c.rect(x - 3, y - 5, 5, 8, RED); c.rect(x - 3, y + 2, 9, 4, RED); c.rect(x - 4, y - 5, 7, 2, WHITE); break;
    case Feast::Befana:  // her broom
      for (int i = 0; i < 9; i++) c.rect(x + 4 - i, y - 7 + i, 2, 1, WOOD);
      for (int i = 0; i < 6; i++) c.rect(x - 5 - i / 2, y + 2 + i, 4 + i, 1, STRAW);
      break;
    case Feast::NewYear:
      for (int i = -1; i <= 1; i++)
        for (int j = -1; j <= 1; j++)
          if (i || j) c.rect(x + i * 5, y + j * 5, 2, 2, (i + j) % 2 ? YELLOW : PINK);
      c.rect(x, y, 2, 2, WHITE);
      break;
    case Feast::Halloween: pumpkin(c, x, y + 5, 5, YELLOW); break;
    case Feast::Easter: painted_egg(c, x, y, 4, 0); break;
    case Feast::Valentine: heart(c, x, y); break;
    case Feast::Spring: flower(c, x, y, 3, PINK); break;
    case Feast::Harvest:
      c.oval(x, y + 1, 5, 5, RED); c.rect(x, y - 6, 1, 3, WOOD); c.rect(x + 1, y - 6, 3, 2, FIR);
      break;
    case Feast::Birthday:
      c.rect(x - 6, y, 13, 6, WHITE); c.rect(x - 6, y, 13, 2, PINK); c.rect(x, y - 4, 1, 4, BLUE); c.rect(x, y - 6, 1, 2, CARROT);
      break;
    default: break;
  }
}

void chain(Canvas &c, Feast which, int x0, int x1, int y, float t) {  // what is strung from one thing to another
  if (which == Feast::Christmas || which == Feast::NewYear) return bulbs(c, x0, x1 - 5, y, t);
  uint16_t a = RED, b = YELLOW;
  if (which == Feast::Halloween) { a = CARROT; b = SOOT; }
  else if (which == Feast::Valentine) { a = RED; b = PINK; }
  else if (which == Feast::Spring) { a = PINK; b = WHITE; }
  else if (which == Feast::Harvest) { a = CARROT; b = STRAW; }
  else if (which == Feast::Easter) { a = PINK; b = BLUE; }
  else if (which == Feast::Befana) { a = C(0x7a5bb0); b = YELLOW; }
  c.rect(x0, y, x1 - x0, 1, DARK);
  for (int x = x0 + 2, i = 0; x + 5 <= x1; x += 8, i++)
    for (int k = 0; k < 3; k++) c.rect(x + k, y + 1 + k, 5 - k * 2, 1, i % 2 ? b : a);
}

void flower_pot(Canvas &c, int x, uint16_t col, int base = 110) {
  c.rect(x, base - 12, 1, 6, FIR); flower(c, x, base - 13, 3, col);
  c.rect(x - 4, base - 6, 9, 6, C(0xb5652f));
}

void sheaf(Canvas &c, int x, int base) {  // corn, tied in the middle
  for (int i = -3; i <= 3; i++)
    for (int k = 0; k < 20; k++) c.rect(x + i * (k > 10 ? k - 10 : 10 - k) / 5, base - k, 1, 1, STRAW);
  c.rect(x - 3, base - 11, 7, 2, WOOD);
}

void apples(Canvas &c, int x, int base) {  // a basket of them
  for (int i = 0; i < 3; i++) c.oval(x - 5 + i * 5, base - 9 - (i == 1) * 2, 3, 3, i == 1 ? YELLOW : RED);
  c.rect(x - 9, base - 8, 19, 8, WOOD); c.rect(x - 9, base - 5, 19, 1, STRAW);
}

void scarecrow(Canvas &c, int x, int y, float wave) {  // feet at y
  c.rect(x - 1, y - 14, 3, 14, WOOD);
  c.rect(x - 7, y - 24, 15, 12, C(0x3f6fb5));
  c.rect(x - 14, y - 23, 7, 3, C(0x3f6fb5)); c.rect(x - 16, y - 23, 2, 4, STRAW);
  c.rect(x + 8, y - 23 - int(wave), 7, 3, C(0x3f6fb5)); c.rect(x + 15, y - 24 - int(wave), 2, 5, STRAW);
  c.oval(x, y - 29, 6, 5, STRAW);
  c.rect(x - 3, y - 31, 2, 2, DARK); c.rect(x + 2, y - 31, 2, 2, DARK); c.rect(x - 2, y - 27, 5, 1, DARK);
  c.rect(x - 9, y - 35, 19, 2, DARK); c.rect(x - 5, y - 40, 11, 5, DARK);
}

void cake_table(Canvas &c, int x, int base, float t) {
  c.rect(x - 11, base - 10, 23, 2, WOOD); c.rect(x - 9, base - 8, 2, 8, WOOD); c.rect(x + 8, base - 8, 2, 8, WOOD);
  c.rect(x - 7, base - 18, 15, 8, WHITE); c.rect(x - 7, base - 18, 15, 3, PINK);
  for (int i = -1; i <= 1; i++) { c.rect(x + i * 5, base - 22, 1, 4, BLUE); c.rect(x + i * 5, base - 24 + int(t * 6 + i) % 2, 1, 2, CARROT); }
}

}  // namespace

void feast_lighthouse(Canvas &c, Feast which, int shown, int x, float t) {
  if (which == Feast::None) return;
  if (shown >= 1) emblem(c, which, x, 93);
  if (shown >= 3) chain(c, which, x - 10, x + 11, 53, t);
  if (shown >= 5) emblem(c, which, x, 68);
  if (shown >= 7) emblem(c, which, x + 20, 103);
}

void feast_street(Canvas &c, Feast which, int shown, int cafe, int bakery, int fruit, int square, int door, float t) {
  if (which == Feast::None) return;
  if (shown >= 1) emblem(c, which, cafe + 12, 56);
  if (shown >= 2) emblem(c, which, bakery + 15, 56);
  if (shown >= 3) chain(c, which, cafe + 32, bakery - 30, 49, t);
  if (shown >= 4) emblem(c, which, door, 59);
  if (shown >= 5) { emblem(c, which, square - 14, 82); emblem(c, which, square + 14, 82); }
  if (shown >= 6) { chain(c, which, bakery + 30, fruit - 26, 49, t); chain(c, which, square + 26, door - 24, 49, t); }
  if (shown >= 7) { emblem(c, which, fruit, 42); chain(c, which, fruit + 26, square - 26, 49, t); }
}

void feast_outside(Canvas &c, Feast which, int shown, int x, int lv, bool night, float t) {
  const int l = lv < 2 ? 0 : 14, r = lv < 1 ? 32 : lv < 3 ? 42 : 56, top = lv < 3 ? 86 : 80;
  const int left = x - l - 4, right = x + r + 4, yard = x + r + 22;
  const uint16_t warm = night ? C(0xffcf5a) : YELLOW;
  switch (which) {
    case Feast::Christmas:
      if (shown >= 1) { c.oval(x + 16, 97, 4, 4, FIR); c.oval(x + 16, 97, 1, 1, C(0x5a3a22)); c.rect(x + 15, 100, 3, 2, RED); }  // wreath
      if (shown >= 3) bulbs(c, left, right - 5, top, t);
      if (shown >= 5) fir(c, yard, 110, t);
      if (shown >= 7) {  // snowman
        const int sx = x - l - 38;
        c.oval(sx, 104, 8, 7, WHITE); c.oval(sx, 93, 5, 5, WHITE);
        c.rect(sx - 2, 91, 1, 2, DARK); c.rect(sx + 2, 91, 1, 2, DARK); c.rect(sx, 94, 4, 2, CARROT);
        c.rect(sx - 5, 88, 11, 1, DARK); c.rect(sx - 3, 82, 7, 6, DARK); c.rect(sx - 5, 97, 11, 2, RED);
      }
      break;
    case Feast::Nicholas:
      if (shown >= 1) { c.rect(x + 22, 101, 7, 5, WOOD); c.rect(x + 27, 103, 4, 3, WOOD); c.rect(x + 22, 98, 6, 3, STRAW); }  // the clog, with hay
      if (shown >= 3) { c.rect(yard, 88, 2, 22, WOOD); c.oval(yard + 1, 86, 6, 7, CARROT); c.rect(yard - 1, 83, 4, 6, warm); }  // lantern
      if (shown >= 5) bunting(c, left, right, top);
      if (shown >= 7) {  // carrots for his donkey
        const int bx = x - l - 34;
        c.rect(bx - 6, 101, 12, 9, C(0x8d8d98));
        for (int i = 0; i < 3; i++) { c.rect(bx - 4 + i * 4, 95 - (i == 1) * 2, 3, 7, CARROT); c.rect(bx - 3 + i * 4, 92 - (i == 1) * 2, 1, 3, FIR); }
      }
      break;
    case Feast::NewYear:
      if (shown >= 1) bulbs(c, left, right - 5, top, t * 2);
      if (shown >= 3) balloon_bunch(c, x - l - 12, 80, t);
      if (shown >= 5)
        for (int i = 0; i < 3; i++) {  // paper lanterns across the yard
          const int px = right + 6 + i * 12;
          c.rect(px - 6, 80, 12, 1, DARK);
          c.oval(px, 85, 4, 5, i == 1 ? warm : RED); c.rect(px - 2, 80, 5, 1, DARK);
        }
      break;
    case Feast::Befana:
      if (shown >= 1) {  // a broom by the door
        for (int i = 0; i < 18; i++) c.rect(x + 23 + i / 4, 82 + i, 2, 1, WOOD);
        for (int i = 0; i < 8; i++) c.rect(x + 26 - i / 2, 99 + i, 4 + i, 1, STRAW);
      }
      if (shown >= 3) { c.rect(x + 15, 87, 3, 3, warm); c.rect(x + 13, 88, 7, 1, warm); c.rect(x + 16, 85, 1, 7, warm); }  // a star over the door
      break;
    case Feast::Halloween:
      if (shown >= 1) pumpkin(c, x + 24, 110, 5, warm);
      if (shown >= 3) { web(c, left, top, 1); bat(c, x - 2, top - 12, t); bat(c, x + 24, top - 18, t); bat(c, right - 4, top - 6, t); }
      if (shown >= 5) { branches(c, yard, 110, 34); ghost(c, yard + 9, 99, t); }
      if (shown >= 7) {  // a tombstone and more pumpkins
        const int sx = x - l - 38;
        c.oval(sx, 97, 7, 7, C(0x8d8d98)); c.rect(sx - 7, 97, 15, 13, C(0x8d8d98));
        c.rect(sx, 95, 1, 7, DARK); c.rect(sx - 2, 97, 5, 1, DARK);
        pumpkin(c, sx + 13, 110, 4, warm); pumpkin(c, sx - 12, 110, 3, warm);
      }
      break;
    case Feast::Easter:
      if (shown >= 1) for (int i = 0; i < 8; i++) {  // a wreath of little eggs
        static constexpr int8_t AT[8][2] = {{0, -5}, {4, -4}, {5, 0}, {4, 4}, {0, 5}, {-4, 4}, {-5, 0}, {-4, -4}};
        painted_egg(c, x + 16 + AT[i][0], 96 + AT[i][1], 1, i);
      }
      if (shown >= 3) { c.rect(left, top, right - left, 1, FIR); for (int i = left + 4, k = 0; i < right - 2; i += 9, k++) painted_egg(c, i, top + 4, 2, k); }
      if (shown >= 5) {
        branches(c, yard, 110, 34); blossom(c, yard, 82, 14);
        for (int i = 0; i < 3; i++) painted_egg(c, yard - 8 + i * 8, 94 + (i & 1) * 3, 2, i);
      }
      if (shown >= 7) {  // chicks in a nest
        const int sx = x - l - 38;
        for (int i = 0; i < 2; i++) { c.oval(sx - 4 + i * 9, 101, 4, 4, YELLOW); c.rect(sx - 5 + i * 9, 99, 1, 2, DARK); c.rect(sx - 2 + i * 9, 102, 3, 2, CARROT); }
        c.oval(sx, 107, 13, 4, STRAW); c.rect(sx - 11, 106, 23, 1, WOOD);
      }
      break;
    case Feast::Valentine:
      if (shown >= 1) { heart(c, x + 16, 97); c.rect(x + 15, 103, 3, 3, PINK); }
      if (shown >= 3) chain(c, which, left, right, top, t);
      if (shown >= 5)
        for (int i = 0; i < 3; i++) {  // heart balloons in the yard
          const int bx = yard - 6 + i * 9, by = 80 + (i & 1) * 7 + int(t * 2 + i) % 2;
          c.rect(bx, by + 4, 1, 106 - by, PALE); heart(c, bx, by);
        }
      if (shown >= 7) for (int i = 0; i < 3; i++) flower_pot(c, x - l - 44 + i * 12, RED);
      break;
    case Feast::Spring:
      if (shown >= 1) flower_pot(c, x + 26, YELLOW);
      if (shown >= 3) { c.rect(left, top, right - left, 1, FIR); for (int i = left + 4, k = 0; i < right - 2; i += 10, k++) flower(c, i, top + 3, 2, k % 2 ? PINK : YELLOW); }
      if (shown >= 5) { branches(c, yard, 110, 34); blossom(c, yard, 80, 22); }
      if (shown >= 7) {
        for (int i = 0; i < 5; i++) { const int fx = x - l - 48 + i * 9; c.rect(fx, 102, 1, 8, FIR); flower(c, fx, 101 + (i & 1) * 2, 3, i % 3 == 0 ? PINK : i % 3 == 1 ? YELLOW : BLUE); }
      }
      break;
    case Feast::Harvest:
      if (shown >= 1) sheaf(c, x + 25, 110);
      if (shown >= 3) chain(c, which, left, right, top, t);
      if (shown >= 5) {  // hay bales
        c.rect(yard - 10, 98, 22, 12, STRAW); c.rect(yard - 10, 102, 22, 1, WOOD); c.rect(yard - 4, 87, 20, 11, STRAW); c.rect(yard - 4, 91, 20, 1, WOOD);
      }
      if (shown >= 7) { apples(c, x - l - 40, 110); pumpkin(c, x - l - 22, 110, 4, CARROT); }
      break;
    case Feast::Birthday:
      if (shown >= 1) balloon_bunch(c, x + 27, 84, t);
      if (shown >= 3) bunting(c, left, right, top);
      if (shown >= 5) balloon_bunch(c, yard, 78, t);
      if (shown >= 7) cake_table(c, x - l - 38, 110, t);
      break;
    default: break;
  }
}

void feast_room(Canvas &c, Feast which, int shown, int cam, int hearth, int lv, float t) {
  const int fire = hearth - cam, tree = 332 - cam, sofa = int(SOFA) - cam, hw = lv < 2 ? 14 : lv < 3 ? 19 : 23;
  switch (which) {
    case Feast::Christmas:
      if (shown >= 2) {
        fir(c, tree, 110, t);
        c.rect(tree + 5, 104, 8, 6, RED); c.rect(tree + 8, 104, 2, 6, YELLOW); c.rect(tree - 13, 105, 7, 5, BLUE); c.rect(tree - 11, 105, 2, 5, WHITE);
      }
      if (shown >= 4) for (int i = 0; i < 3; i++) stocking(c, fire - hw + 2 + i * (hw - 4), 69, i == 1 ? FIR : RED);
      if (shown >= 6)
        for (int x = -cam % 40; x < W; x += 40) {  // garland round the room
          for (int i = 0; i < 40; i += 4) c.oval(x + i, 2 + (i < 20 ? i : 40 - i) / 4, 2, 2, FIR);
          c.rect(x + 19, 7, 3, 3, RED);
        }
      break;
    case Feast::Nicholas:
      if (shown >= 2) { c.rect(fire + hw + 4, 99, 6, 10, C(0x5a3a22)); c.rect(fire + hw + 4, 106, 11, 4, C(0x5a3a22)); }  // his boot, waiting
      if (shown >= 4) {  // a bishop's hat and crook on the wall
        const int x = fire - 6;
        for (int i = 0; i < 16; i++) c.rect(x - i / 2, 6 + i, i + 1, 1, RED);
        c.rect(x - 7, 22, 15, 3, YELLOW); c.rect(x, 12, 1, 9, YELLOW); c.rect(x - 2, 15, 5, 1, YELLOW);
        c.rect(x + 14, 10, 2, 18, YELLOW); c.rect(x + 10, 8, 5, 2, YELLOW); c.rect(x + 10, 10, 2, 4, YELLOW);
      }
      if (shown >= 6) {  // biscuits left out
        c.rect(tree - 8, 102, 17, 8, WOOD); c.oval(tree, 101, 9, 2, WHITE);
        for (int i = 0; i < 3; i++) c.oval(tree - 5 + i * 5, 99, 2, 2, C(0xb5742f));
      }
      break;
    case Feast::NewYear:
      if (shown >= 2)
        for (int x = -cam % 60; x < W; x += 60) { bunting(c, x, x + 30, 3); bunting(c, x + 30, x + 60, 6); }
      if (shown >= 4) {  // a clock, waiting for twelve
        c.oval(fire, 17, 11, 11, YELLOW); c.oval(fire, 17, 9, 9, WHITE);
        c.rect(fire, 10, 1, 8, DARK); c.rect(fire - 2, 12, 1, 6, DARK);
        balloon_bunch(c, sofa - 38, 66, t);
      }
      break;
    case Feast::Befana:
      if (shown >= 2) for (int i = 0; i < 2; i++) stocking(c, fire - hw + 3 + i * (2 * hw - 14), 69, i ? C(0x7a5bb0) : RED);
      if (shown >= 4)
        for (int i = 0; i < 6; i++) {  // paper stars
          const int x = sofa - 36 + i * 14, y = 5 + (i & 1) * 4;
          c.rect(x + 2, 0, 1, y, PALE); c.rect(x, y + 2, 5, 1, YELLOW); c.rect(x + 2, y, 1, 5, YELLOW); c.rect(x + 1, y + 1, 3, 3, YELLOW);
        }
      break;
    case Feast::Halloween:
      if (shown >= 2) { c.rect(tree - 8, 102, 17, 8, WOOD); pumpkin(c, tree, 102, 7, YELLOW); }
      if (shown >= 4) for (int i = 0; i < 4; i++) bat(c, sofa - 36 + i * 24, 7 + (i & 1) * 7, t);
      if (shown >= 6) {  // cobwebs and candles
        web(c, 0, 0, 1); web(c, W - 1, 0, -1);
        for (int i = 0; i < 2; i++) {
          const int x = fire - hw + 3 + i * (2 * hw - 8);
          c.rect(x, 69, 3, 8, WHITE); c.oval(x + 1, 66 + int(t * 6 + i) % 2, 1, 2, CARROT);
        }
      }
      break;
    case Feast::Easter:
      if (shown >= 2) {  // a basket of eggs
        c.rect(tree - 8, 102, 17, 8, WOOD);
        for (int i = 0; i < 3; i++) painted_egg(c, tree - 5 + i * 5, 99 - (i == 1), 3, i);
        c.rect(tree - 9, 101, 19, 3, STRAW);
      }
      if (shown >= 4) {  // blossom in a vase, on the mantel
        c.rect(fire - 3, 68, 7, 9, BLUE); c.rect(fire, 58, 1, 10, WOOD); blossom(c, fire, 58, 9);
      }
      if (shown >= 6)
        for (int i = 0; i < 6; i++) {  // paper eggs on threads
          const int x = sofa - 36 + i * 15, y = 8 + (i & 1) * 6;
          c.rect(x, 0, 1, y, PALE); painted_egg(c, x, y + 3, 3, i);
        }
      break;
    case Feast::Valentine:
      if (shown >= 2) {  // roses on the mantel
        c.rect(fire - 3, 69, 7, 8, WHITE);
        for (int i = -1; i <= 1; i++) { c.rect(fire + i * 4, 62 + (i == 0 ? -3 : 0), 1, 10, FIR); c.oval(fire + i * 4, 62 + (i == 0 ? -3 : 0), 2, 2, RED); }
      }
      if (shown >= 4) for (int i = 0; i < 6; i++) { const int x = sofa - 36 + i * 15, y = 8 + (i & 1) * 6; c.rect(x, 0, 1, y, PALE); heart(c, x, y + 3); }
      if (shown >= 6) { c.rect(tree - 8, 100, 17, 10, RED); c.rect(tree - 1, 100, 3, 10, PINK); heart(c, tree, 96); }  // chocolates
      break;
    case Feast::Spring:
      if (shown >= 2) { c.rect(fire - 3, 69, 7, 8, BLUE); c.rect(fire, 58, 1, 11, FIR); flower(c, fire, 58, 3, YELLOW); flower(c, fire - 6, 63, 2, PINK); flower(c, fire + 6, 63, 2, WHITE); }
      if (shown >= 4) for (int i = 0; i < 5; i++) {  // paper butterflies
        const int x = sofa - 36 + i * 18, y = 8 + (i & 1) * 7;
        const uint16_t col = i % 2 ? PINK : YELLOW;
        c.rect(x, 0, 1, y, PALE); c.rect(x - 4, y, 4, 4, col); c.rect(x + 1, y, 4, 4, col); c.rect(x, y + 1, 1, 4, INK);
      }
      if (shown >= 6) flower_pot(c, tree, PINK);
      break;
    case Feast::Harvest:
      if (shown >= 2) apples(c, tree, 110);
      if (shown >= 4) sheaf(c, fire + hw + 10, 110);
      if (shown >= 6) for (int x = -cam % 60; x < W; x += 60) { chain(c, which, x, x + 60, 4, t); }
      break;
    case Feast::Birthday:
      if (shown >= 2) cake_table(c, tree, 110, t);
      if (shown >= 4) for (int x = -cam % 60; x < W; x += 60) { bunting(c, x, x + 30, 3); bunting(c, x + 30, x + 60, 6); }
      if (shown >= 6) { balloon_bunch(c, sofa - 38, 66, t); balloon_bunch(c, sofa + 38, 62, t); }
      break;
    default: break;
  }
}

void feast_guest(Canvas &c, Feast which, int x, float t) {  // our own: feet at y 111
  const int y = 111 + int(t * 2) % 2, wave = int(t * 4) % 2 * 2;
  const uint16_t skin = C(0xf1c27d);
  if (which == Feast::Befana) {  // headscarf, shawl, a broom in hand
    for (int i = 0; i < 18; i++) c.rect(x - 7 - i / 3, y - 22 + i, 14 + i * 2 / 3, 1, C(0x5b4a78));
    c.oval(x, y - 26, 6, 6, C(0x8a3b4a)); c.oval(x, y - 24, 4, 4, skin);
    c.rect(x - 7, y - 22, 15, 3, C(0xb5742f));
    for (int i = 0; i < 26; i++) c.rect(x + 13 - i / 9, y - 28 + i, 2, 1, WOOD);
    for (int i = 0; i < 6; i++) c.rect(x + 11 - i / 2, y - 3 + i / 2, 5 + i, 1, STRAW);
  } else if (which == Feast::Halloween) {  // three little ghosts with a bag
    ghost(c, x - 13, y, t + .7f); ghost(c, x + 13, y - 1, t + 1.4f); ghost(c, x, y, t);
    c.rect(x - 5, y - 6, 9, 6, CARROT); c.rect(x - 3, y - 8, 5, 2, DARK);
    return;
  } else if (which == Feast::Easter) {  // a rabbit with a basket
    const uint16_t fur = C(0xe8e0d4);
    c.oval(x - 3, y - 35, 2, 9, fur); c.oval(x + 4, y - 35, 2, 9, fur); c.rect(x - 3, y - 39, 1, 8, PINK); c.rect(x + 4, y - 39, 1, 8, PINK);
    c.oval(x, y - 10, 9, 10, fur); c.oval(x, y - 24, 7, 6, fur);
    c.rect(x - 3, y - 26, 2, 3, DARK); c.rect(x + 2, y - 26, 2, 3, DARK); c.rect(x, y - 22, 2, 2, PINK);
    c.oval(x - 5, y - 1, 4, 2, fur); c.oval(x + 5, y - 1, 4, 2, fur);
    c.rect(x + 9, y - 13, 11, 2, WOOD); for (int i = 0; i < 2; i++) painted_egg(c, x + 12 + i * 5, y - 12, 2, i); c.rect(x + 9, y - 10, 11, 7, STRAW);
    c.oval(x - 10, y - 16 - wave, 3, 2, fur);
    return;
  } else if (which == Feast::Valentine) {  // a dove with a card
    const int by = y - 18 + int(2 * std::sin(t * 3));
    c.oval(x, by, 9, 6, WHITE); c.oval(x - 7, by - 6, 4, 4, WHITE); c.rect(x - 13, by - 6, 3, 2, CARROT); c.rect(x - 8, by - 7, 1, 2, DARK);
    c.oval(x + 3, by - 3 - wave * 3, 5, 3, PALE); c.rect(x + 8, by, 6, 3, WHITE);
    c.rect(x - 17, by - 4, 13, 9, C(0xfff0c2)); heart(c, x - 11, by);
    return;
  } else if (which == Feast::Harvest) {
    scarecrow(c, x, y, wave * 3);
    return;
  } else if (which == Feast::Birthday) {  // two friends and a cake
    for (int i = -1; i <= 1; i += 2) {
      const int fx = x + i * 13, fy = y - (i > 0 ? wave : 0);
      const uint16_t col = i < 0 ? C(0x7fd0a8) : C(0xffb15a);
      c.oval(fx, fy - 10, 8, 10, col); c.rect(fx - 3, fy - 13, 2, 2, DARK); c.rect(fx + 2, fy - 13, 2, 2, DARK); c.rect(fx - 2, fy - 8, 5, 1, DARK);
      for (int k = 0; k < 8; k++) c.rect(fx - k / 2, fy - 28 + k, k + 1, 1, i < 0 ? PINK : BLUE);  // party hat
    }
    emblem(c, which, x, y - 4);
    return;
  } else {
    const bool bishop = which == Feast::Nicholas;
    const uint16_t coat = bishop ? C(0x8a2a8a) : RED;
    for (int i = 0; i < 18; i++) c.rect(x - 7 - i / 5, y - 20 + i, 15 + i * 2 / 5, 1, coat);
    c.rect(bishop ? x : x - 8, bishop ? y - 18 : y - 10, bishop ? 2 : 17, bishop ? 18 : 3, bishop ? YELLOW : DARK);
    c.oval(x, y - 25, 5, 5, skin);
    c.oval(x, y - 20, 6, 5, WHITE);  // the beard
    if (bishop) {
      for (int i = 0; i < 10; i++) c.rect(x - i / 2, y - 39 + i, i + 1, 1, RED);
      c.rect(x - 5, y - 30, 11, 2, YELLOW);
      c.rect(x + 12, y - 34, 2, 34, YELLOW); c.rect(x + 8, y - 36, 6, 2, YELLOW); c.rect(x + 8, y - 34, 2, 4, YELLOW);
    } else {
      for (int i = 0; i < 9; i++) c.rect(x - i / 2 + (8 - i) / 2, y - 37 + i, i + 1, 1, RED);
      c.rect(x - 6, y - 29, 13, 2, WHITE); c.oval(x + 5, y - 36, 2, 2, WHITE);
      c.oval(x - 13, y - 6, 6, 6, C(0x8a5629)); c.rect(x - 14, y - 13, 3, 2, WOOD);  // the sack
    }
  }
  c.rect(x - 2, y - 26 + (which == Feast::Befana ? 2 : 0), 1, 2, DARK); c.rect(x + 2, y - 26 + (which == Feast::Befana ? 2 : 0), 1, 2, DARK);
  c.oval(x - 10, y - 18 - wave, 2, 2, skin);  // waving
}

void feast_trace(Canvas &c, Feast which, int x) {  // what was left, and who it was
  if (which == Feast::Nicholas) {  // a boot full of sweets
    c.rect(x, 101, 7, 10, C(0x5a3a22)); c.rect(x, 108, 12, 4, C(0x5a3a22));
    c.oval(x + 2, 99, 2, 2, PINK); c.oval(x + 5, 98, 2, 2, YELLOW); c.oval(x + 4, 96, 2, 2, BLUE);
  } else if (which == Feast::Christmas) {  // a parcel
    c.rect(x, 101, 13, 11, BLUE); c.rect(x + 5, 101, 3, 11, YELLOW); c.rect(x, 105, 13, 2, YELLOW);
    c.oval(x + 4, 99, 2, 2, YELLOW); c.oval(x + 9, 99, 2, 2, YELLOW);
  } else if (which == Feast::Befana) {  // a full stocking and sooty footprints
    stocking(c, x, 101, RED); c.oval(x + 2, 100, 3, 2, PINK);
    for (int i = 0; i < 4; i++) c.oval(x + 16 + i * 9, 111 + (i & 1) * 3, 2, 1, DARK);
  } else if (which == Feast::Halloween) {  // a little lantern and sweets they dropped
    pumpkin(c, x + 5, 112, 5, YELLOW);
    for (int i = 0; i < 4; i++) c.oval(x + 17 + i * 8, 110 + (i & 1) * 3, 2, 2, i % 2 ? PINK : BLUE);
  } else if (which == Feast::Easter) {  // a basket and paw prints going off
    c.rect(x, 104, 13, 8, STRAW); for (int i = 0; i < 2; i++) painted_egg(c, x + 4 + i * 6, 103, 2, i);
    for (int i = 0; i < 4; i++) { const int px = x + 19 + i * 9, py = 111 + (i & 1) * 3; c.oval(px, py, 2, 1, DARK); c.rect(px + 3, py - 2, 1, 1, DARK); c.rect(px + 3, py + 2, 1, 1, DARK); }
  } else if (which == Feast::Valentine) {  // a card and petals
    c.rect(x, 101, 14, 10, C(0xfff0c2)); heart(c, x + 7, 105);
    for (int i = 0; i < 4; i++) c.oval(x + 19 + i * 7, 110 + (i & 1) * 3, 2, 1, i % 2 ? PINK : RED);
  } else if (which == Feast::Harvest) {  // straw and apples
    for (int i = 0; i < 9; i++) c.rect(x + 12 + i * 4, 111 + (i * 3) % 4, 5, 1, STRAW);
    apples(c, x + 4, 112);
  } else if (which == Feast::Birthday) {  // a parcel with a balloon
    c.rect(x, 102, 12, 10, PINK); c.rect(x + 5, 102, 2, 10, WHITE);
    c.rect(x + 14, 88, 1, 24, PALE); c.oval(x + 14, 85, 4, 5, BLUE);
  }
}

void feast_egg(Canvas &c, int x, int k) {  // half hidden in a tuft of grass
  painted_egg(c, x, 108, 3, k);
  for (int i = -5; i <= 5; i += 2) c.rect(x + i, 110 - (i & 2), 1, 3 + (i & 2), FIR);
}

void fireworks(Canvas &c, int x0, int x1, int y0, int h, float t) {  // bursts that open and fade
  static constexpr uint16_t COL[4] = {RED, YELLOW, BLUE, PINK};
  static constexpr int8_t DIR[8][2] = {{1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}};
  const int w = std::max(1, x1 - x0), n = w / 60 + 1;
  for (int i = 0; i < n; i++) {
    const float age = t * .7f + i * .37f;
    const int turn = int(age), r = 3 + int((age - turn) * 12);
    const int x = x0 + (turn * 47 + i * 71) % w, y = y0 + (turn * 13 + i * 29) % std::max(1, h);
    for (auto &d : DIR) {
      const int k = d[0] && d[1] ? r * 7 / 10 : r;
      c.rect(x + d[0] * k, y + d[1] * k, 2, 2, COL[(turn + i) % 4]);
      c.rect(x + d[0] * k / 2, y + d[1] * k / 2, 1, 1, WHITE);
    }
  }
}
