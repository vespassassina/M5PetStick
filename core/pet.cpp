#include "draw.h"
#include <cmath>
// Who he is: eight kinds, four coats, six ages.
namespace draw {
static constexpr Look LOOKS[SPECIES] = {
    {C(0xfff1dc), C(0xfffaf0), C(0x69b84a), C(0xfff1dc), C(0x69b84a), C(0xd8483b), C(0xb0352c)},  // Pip
    {C(0xf2822e), C(0xffe0b0), C(0x8a3410), C(0xffc07a), C(0xd9531e), C(0x2f8f8a), C(0x24706c)},  // Ember
    {C(0x55c4e8), C(0xc8f0ff), C(0xff6fa8), C(0xbfeaff), C(0x2a8fd6), C(0xffc93b), C(0xe0a520)},  // Bubble
    {C(0xc9a58a), C(0xf6e8da), C(0x8c674c), C(0xe9d6c4), C(0x8c674c), C(0x4f8f3a), C(0x3b702b)},  // Clover
    {C(0x9a6fd0), C(0xe6d4ff), C(0xffc45a), C(0xd3b8f5), C(0x6d45a8), C(0xffa53b), C(0xd6812a)},  // Plum
    {C(0x3a4a6a), C(0xffffff), C(0xff9d2e), C(0xdfe6f2), C(0x3a4a6a), C(0xd8483b), C(0xb0352c)},  // Pebble
    {C(0xffd84a), C(0xfff0a8), C(0x4a3520), C(0xffe99a), C(0x4a3520), C(0x3f7fd6), C(0x2f62aa)},  // Buzz
    {C(0xaab4c8), C(0xf0f3fa), C(0x66718c), C(0xd8deea), C(0x66718c), C(0xe0609a), C(0xb84478)},  // Mochi
};
constexpr uint16_t PINK = C(0xffb0c0), CREAM = C(0xfff4d6), WING = C(0xd8f0ff);

Look look(Kin k) {
  Look l = LOOKS[(k / COATS) % SPECIES];
  if (k % COATS == GOLDEN) {
    l.body = C(0xf7b21c);
    l.belly = C(0xfff0b0);
    l.shell = C(0xffcf4a);
    l.spot = C(0xfff6d0);
  }
  if (k % COATS == 2) l.mark = k / COATS == 6 ? l.mark : WHITE;
  return l;
}

static void behind(Canvas &c, int sp, const Look &l, int x, int y, float t, int side, bool asleep, bool moving, int wide) {
  switch (sp) {
    case 1:  // Ember: ears and tail
      for (int s : {-1, 1})
        for (int i = 0; i < 7; i++) c.rect(x + s * 8 - i / 2, y - 16 + i, i + 1, 1, i < 3 ? l.mark : l.body);
      c.oval(x - side * (15 + wide), y + 2, 6, 4, l.body);
      c.oval(x - side * (19 + wide), y, 3, 2, l.belly);
      break;
    case 2:  // Bubble: antennae
      for (int s : {-1, 1}) {
        c.rect(x + s * 6, y - 17, 1, 8, l.body);
        c.oval(x + s * 6, y - 18, 2, 2, l.mark == WHITE ? WHITE : l.mark);
      }
      break;
    case 3: {  // Clover: ears, one folds now and then, both when asleep
      const bool fold = asleep || std::fmod(t, 7.f) < .6f;
      c.oval(x - 5, y - 17, 3, 9, l.body);
      c.oval(x - 5, y - 16, 1, 6, PINK);
      c.oval(x + 5, y - (fold ? 13 : 17), 3, fold ? 5 : 9, l.body);
      if (fold) c.oval(x + 9, y - 16, 5, 3, l.body);
      else c.oval(x + 5, y - 16, 1, 6, PINK);
      c.oval(x - (side ? side : 1) * (13 + wide), y + 5, 3, 3, WHITE);
      break;
    }
    case 4: {  // Plum: horns, small wings, a tail with a point
      for (int s : {-1, 1}) {
        for (int i = 0; i < 6; i++) c.rect(x + s * 6 - i / 2, y - 16 + i, i / 2 * 2 + 1, 1, CREAM);
        const int up = moving ? int(t * 8) % 2 * 3 : int(t * 1.5f) % 2;
        for (int i = 0; i < 8; i++) c.rect(s > 0 ? x + 10 + wide : x - 10 - wide - 9 + i, y - 6 + i - (i < 4 ? up : 0), 10 - i, 1, i % 3 == 2 ? l.spot : l.mark == WHITE ? C(0xffc45a) : l.mark);
      }
      const int d = side ? side : 1;
      for (int i = 0; i < 6; i++) c.rect(x - d * (10 + wide + i * 2) - 1, y + 8 - i * i / 7, 4, 3, l.body);
      c.rect(x - d * (22 + wide) - 1, y + 2, 3, 4, l.spot);
      break;
    }
    case 5:  // Pebble: flippers
      for (int s : {-1, 1}) c.oval(x + s * (13 + wide), y + 3 - (moving ? int(t * 8) % 2 * 3 : 0), 3, 6, l.body);
      break;
    case 6: {  // Buzz: wings and feelers
      const int beat = asleep ? 0 : int(t * (moving ? 16 : 4)) % 2;
      for (int s : {-1, 1}) {
        c.oval(x + s * (13 + wide), y - 8 + beat * 2, 7, 5 - beat, WING);
        c.rect(x + s * 5, y - 16, 1, 7, INK);
        c.oval(x + s * 6, y - 17, 1, 1, INK);
      }
      break;
    }
    case 7: {  // Mochi: ears, and a tail that thinks
      for (int s : {-1, 1})
        for (int i = 0; i < 8; i++) {
          c.rect(x + s * 8 - i / 2 - 1, y - 16 + i, i + 2, 1, l.body);
          if (i > 2) c.rect(x + s * 8 - i / 4, y - 15 + i, i / 2 + 1, 1, PINK);
        }
      const int d = side ? side : 1, sway = asleep ? 0 : std::lround(2 * std::sin(t * 2));
      for (int i = 0; i < 12; i++) c.rect(x - d * (12 + wide + std::min(i, 5)) - 1 - d * (i > 7 ? sway : 0), y + 7 - i, 3, 2, i > 8 ? l.mark : l.body);
      break;
    }
  }
}

void creature(Canvas &c, Kin k, int x, int y, bool asleep, bool moving, bool mouth, float t, int dir, Face face, int st) {
  const int how = st >> 4;
  st &= 15;
  const Look l = look(k);
  const int sp = (k / COATS) % SPECIES, coat = k % COATS;
  const bool baby = st == Baby;
  const Build b = baby ? Build::Plain : Build(how);
  const int wide = b == Build::Chubby ? 4 : b == Build::Slim ? -2 : 0;
  if (face == Face::No) dir = int(t * 6) % 2 ? 3 : -3;
  int step = moving ? int(t * 8) % 2 : 0;
  c.rect(x - 8 + baby, y + 9 + step, 5 - baby, 3, l.mark);
  c.rect(x + 4, y + 10 - step, 5 - baby, 3, l.mark);
  if (coat == 2 && sp == 6) for (int f : {x - 8, x + 4}) c.rect(f + baby, y + 10, 5 - baby, 2, WHITE);
  y -= step;
  if (baby) y += 2;  // small, and close to the ground
  behind(c, sp, l, x, y, t, dir > 0 ? 1 : dir < 0 ? -1 : 0, asleep, moving, std::max(0, wide));
  const int rx = (sp == 2 ? 14 : 12) - baby * 2 + wide, ry = (asleep ? 9 - baby : (sp == 2 ? 10 : 11) - baby * 2) + (b == Build::Chubby);
  c.oval(x, y, rx, ry, l.body);
  const bool back = face == Face::Back;
  if (sp == 6)  // stripes
    for (int j : {4, 8}) {
      if (j > ry - 1) continue;
      const int w = std::lround(rx * std::sqrt(1.f - float((j + 1) * (j + 1)) / ((ry + 1) * (ry + 1))));
      c.rect(x - w, y + j, w * 2 + 1, 2, l.mark);
    }
  else if (!back) c.oval(x, y + 4, 7 + std::max(0, wide), 5 - baby + (b == Build::Chubby), l.belly);
  if (sp == 5 && !back) for (int s : {-1, 1}) c.oval(x + s * 4, y - 2, 5, 5, l.belly);  // a white face
  if (sp == 7) for (int i : {-3, 0, 3}) c.rect(x + i, y - ry + 1, 1, i ? 2 : 3, l.mark == WHITE ? C(0x66718c) : l.mark);
  if (sp == 1 && back) { c.oval(x + 3, y + 5, 6, 4, l.mark); c.oval(x + 7, y + 3, 3, 2, l.belly); }  // tail
  if (sp == 0) {  // Pip: sprout
    const uint16_t leaf = coat == 2 ? C(0x69b84a) : l.mark;
    c.rect(x, y - ry - 5, 2, 6, C(0x3f8f34));
    c.oval(x - 3, y - ry - 5, 3, 2, leaf);
    c.oval(x + 4, y - ry - 6, 3, 2, leaf);
  }
  if (coat == 1) {  // spotted
    const uint16_t dot = sp == 5 ? C(0x7f93bd) : l.spot;
    c.oval(x + 5, y - ry + 3, 2, 1, dot);
    c.oval(x - 5, y - ry + 2, 1, 1, dot);
    c.oval(x - rx + 3, y + 5, 1, 2, dot);
    c.oval(x + rx - 3, y + 5, 1, 1, dot);
  }
  if (coat == 2 && !back) c.rect(x - 1, y - ry + 1, 3, 3, sp == 0 ? C(0xe2c49a) : WHITE);  // and a blaze
  if (b == Build::Athletic) {  // arms, and a sweatband
    for (int s : {-1, 1}) { c.oval(x + s * (rx + 2), y + 2, 4, 3, l.body); c.oval(x + s * (rx + 4), y - 2, 2, 3, l.body); }
    c.rect(x - rx + 3, y - ry + 3, rx * 2 - 5, 2, RED);
    c.rect(x - 2, y - ry + 3, 5, 2, WHITE);
  }
  if (back) return;
  const bool blink = std::fmod(t + 2, 4.f) < .15f;
  const int e = baby ? 1 : 0;  // eyes closer together
  if (asleep) {
    if (face == Face::Smile) {
      c.rect(x - 2, y + 2, 5, 1, INK);
      c.rect(x - 3, y + 1, 1, 1, INK);
      c.rect(x + 3, y + 1, 1, 1, INK);
      c.rect(x - 10 + e, y + 1, 3, 2, BLUSH);
      c.rect(x + 8 - e, y + 1, 3, 2, BLUSH);
    }
    c.rect(x - 7 + e, y - 1, 5, 1, INK);
    c.rect(x + 3 - e, y - 1, 5, 1, INK);
  } else if (face == Face::Smile && !(mouth && int(t * 8) % 2)) {  // ^ ^
    for (int ex : {x - 7 + dir + e, x + 3 + dir - e}) {
      c.rect(ex, y - 2, 1, 2, INK);
      c.rect(ex + 1, y - 3, 1, 1, INK);
      c.rect(ex + 2, y - 4, 1, 1, INK);
      c.rect(ex + 3, y - 3, 1, 1, INK);
      c.rect(ex + 4, y - 2, 1, 2, INK);
    }
    c.rect(x - 10 + e, y + 1, 3, 2, BLUSH);
    c.rect(x + 8 - e, y + 1, 3, 2, BLUSH);
    if (sp != 5) { c.rect(x - 3, y + 2, 7, 1, INK); c.rect(x - 2, y + 3, 5, 2, INK); c.rect(x - 1, y + 4, 3, 1, RED); }
  } else if (face == Face::Wow) {  // round eyes, round mouth
    for (int ex : {x - 5 + dir + e, x + 5 + dir - e}) {
      c.oval(ex, y - 3, 3, 3, WHITE);
      c.rect(ex - 1 + (dir > 0) - (dir < 0), y - 4, 2, 3, INK);
    }
    c.oval(x + dir / 2, y + 4, 2, 2, INK);
  } else if (face == Face::Strain) {  // > <, and teeth
    for (int s : {-1, 1})
      for (int i = 0; i < 5; i++) c.rect(x + dir + s * (6 - e - (2 - std::abs(i - 2))) - (s > 0 ? 0 : 1), y - 5 + i, 2, 1, INK);
    c.rect(x - 10 + e, y + 1, 3, 2, RED);
    c.rect(x + 8 - e, y + 1, 3, 2, RED);
    c.rect(x - 3 + dir / 2, y + 2, 7, 3, INK);
    c.rect(x - 2 + dir / 2, y + 3, 5, 1, WHITE);
  } else if (face == Face::Dizzy) {  // x x
    for (int s : {-1, 1})
      for (int i = -2; i <= 2; i++) for (int k : {-1, 1}) c.rect(x + s * (5 - e) + i, y - 3 + i * k, 1, 1, INK);
    for (int i = 0; i < 7; i++) c.rect(x - 3 + i, y + 3 + (i / 2) % 2, 1, 1, INK);
  } else if (face == Face::Yawn) {
    c.rect(x - 7 + e, y - 3, 4, 1, INK);
    c.rect(x + 4 - e, y - 3, 4, 1, INK);
    c.oval(x, y + 3, 3, 4, INK);
    c.rect(x - 1, y + 5, 3, 2, BLUSH);
    return;
  } else if (face == Face::Sad || face == Face::Cross) {  // brows up in the middle, or down
    for (int s : {-1, 1}) {
      const int ex = x + s * (5 - e) + dir - 1;
      c.rect(ex, y - 3, 3, 3, INK);
      for (int i = 0; i < 5; i++) c.rect(x + dir + s * (7 - e - i), y - 7 + (face == Face::Cross ? i : 4 - i) / 2, 1, 1, INK);
    }
    const int m = y + (sp == 5 ? 5 : 2);
    c.rect(x - 2, m, 5, 1, INK);  // turned down
    c.rect(x - 3, m + 1, 1, 1, INK);
    c.rect(x + 3, m + 1, 1, 1, INK);
    if (face == Face::Sad) c.rect(x - 7 + e + dir, y + 1, 2, 3, C(0x5ab4ff));  // a tear
    else for (int s : {-1, 1}) c.rect(x + s * (9 - e) - 1, y + 1, 3, 2, RED);
  } else {
    for (int ex : {x - 6 + dir + e, x + 4 + dir - e}) {
      c.rect(ex, y - 4, 3, blink ? 1 : 4, INK);
      if (!blink) c.rect(ex, y - 4, 1, 1, WHITE);
    }
    c.rect(x - 10 + e, y + 1, 3, 2, BLUSH);
    c.rect(x + 8 - e, y + 1, 3, 2, BLUSH);
    const bool open = mouth && int(t * 8) % 2;
    if (sp != 5) c.rect(x - 1, y + 2, 3, open ? 4 : 1, INK);
    else if (open) c.rect(x - 1, y + 4, 3, 2, INK);
  }
  if (sp == 5) { c.rect(x - 2, y + 1, 5, 2, C(0xff9d2e)); c.rect(x - 1, y + 3, 3, 1, C(0xd97a16)); }  // a beak
  if (sp == 7) for (int s : {-1, 1}) { c.rect(s > 0 ? x + 11 : x - 15, y + 1, 5, 1, C(0x66718c)); c.rect(s > 0 ? x + 11 : x - 14, y + 4, 4, 1, C(0x66718c)); }
  if (coat == GOLDEN && !asleep && std::fmod(t, 3.f) < .4f) sparkle(c, x + 13, y - 11);
}

void mortar(Canvas &c, int x, int y) {
  c.rect(x - 7, y - 3, 15, 4, C(0x2a2f4a));
  for (int i = 0; i < 6; i++) { const int w = 4 + (i < 3 ? i : 5 - i) * 5; c.rect(x - w, y - 9 + i, w * 2 + 1, 1, C(0x3d4570)); }
  c.rect(x + 11, y - 6, 1, 7, YELLOW);
  c.rect(x + 10, y, 3, 3, YELLOW);
}

void shell_icon(Canvas &c, int x, int y) {  // scallop shell coin
  c.oval(x, y - 1, 7, 5, C(0xffc99e));
  c.oval(x, y - 1, 5, 4, C(0xffe4cc));
  c.rect(x - 4, y + 3, 9, 2, C(0xe69c73));
  for (int dx : {-3, 0, 3}) c.rect(x + dx, y - 4, 1, 7, C(0xe69c73));
}

void wear_item(Canvas &c, int id, int x, int y, int st) {
  if (st == Baby) y += 2;
  switch (id) {
    case 0:  // Beanie
      c.oval(x, y - 11, 9, 5, C(0x3f88d6));
      c.rect(x - 9, y - 10, 19, 3, C(0x2a64a8));
      c.oval(x, y - 16, 3, 2, WHITE);
      break;
    case 1:  // Cap
      c.oval(x, y - 11, 9, 4, RED);
      c.rect(x - 9, y - 10, 22, 2, C(0x9e2a2b));
      c.rect(x - 2, y - 13, 4, 2, WHITE);
      break;
    case 2:  // Straw hat
      c.oval(x, y - 12, 8, 4, C(0xf0d27a));
      c.rect(x - 8, y - 11, 17, 2, RED);
      c.rect(x - 14, y - 9, 29, 2, C(0xe6c360));
      break;
    case 3:  // Flower
      c.oval(x + 6, y - 13, 3, 3, C(0xff77a8));
      c.oval(x + 10, y - 11, 3, 3, C(0xff77a8));
      c.oval(x + 6, y - 9, 3, 3, C(0xff77a8));
      c.oval(x + 2, y - 11, 3, 3, C(0xff77a8));
      c.oval(x + 6, y - 11, 2, 2, YELLOW);
      break;
    case 4:  // Bow
      c.oval(x - 5, y - 13, 4, 3, C(0xff5c8a));
      c.oval(x + 5, y - 13, 4, 3, C(0xff5c8a));
      c.rect(x - 2, y - 14, 5, 3, RED);
      break;
    case 5:  // Party hat
      for (int i = 0; i < 11; i++) c.rect(x - i / 2, y - 20 + i, i + 1, 1, i % 3 == 0 ? YELLOW : C(0x9b5de5));
      c.oval(x, y - 21, 2, 2, WHITE);
      break;
    case 6:  // Top hat
      c.rect(x - 7, y - 20, 15, 11, C(0x23273a));
      c.rect(x - 7, y - 12, 15, 2, RED);
      c.rect(x - 12, y - 10, 25, 2, C(0x23273a));
      break;
    case 7:  // Crown
      c.rect(x - 8, y - 14, 17, 5, YELLOW);
      for (int dx : {-8, -1, 6}) c.rect(x + dx, y - 18, 3, 4, YELLOW);
      c.rect(x - 1, y - 13, 3, 2, RED);
      c.rect(x - 6, y - 13, 2, 2, C(0x4cc9f0));
      c.rect(x + 5, y - 13, 2, 2, C(0x4cc9f0));
      break;
    case 8:  // Round glasses
      for (int dx : {-5, 5}) { c.oval(x + dx, y - 3, 4, 4, INK); c.oval(x + dx, y - 3, 3, 3, C(0xc8f0ff)); }
      c.rect(x - 1, y - 4, 3, 1, INK);
      break;
    case 9:  // Sunglasses
      for (int dx : {-5, 5}) c.rect(x + dx - 4, y - 6, 8, 5, INK);
      c.rect(x - 1, y - 5, 3, 1, INK);
      for (int dx : {-7, 3}) c.rect(x + dx, y - 5, 2, 1, WHITE);
      break;
    case 10:  // Red scarf
      c.rect(x - 10, y + 5, 21, 3, RED);
      c.rect(x + 5, y + 8, 4, 6, RED);
      c.rect(x + 5, y + 12, 4, 1, YELLOW);
      break;
    case 11:  // Bow tie
      c.rect(x - 5, y + 5, 4, 4, C(0x2b59c3));
      c.rect(x + 2, y + 5, 4, 4, C(0x2b59c3));
      c.rect(x - 1, y + 6, 3, 2, YELLOW);
      break;
  }
}

void wear_all(Canvas &c, const Game &g, int x, int y, bool bed) {
  if (bed) return;  // nightcap wins in bed
  for (int s = 0; s < shop::Slots; s++) {
    const uint8_t id = g.shop.worn[s];
    if (id != shop::NONE && id < shop::ITEMS) wear_item(c, id, x, y, stage(g));
  }
  if (g.made.kind == 1 && g.made.w >= 4 && g.made.h >= 4) {  // Sprint 15: custom Maker hat
    static constexpr uint16_t PAL[8] = {0, RED, YELLOW, C(0x4fae4a), C(0x3a9bd9), WHITE, WOOD, INK};
    const int x0 = x - g.made.w / 2, y0 = y - 10 - g.made.h + (stage(g) == Baby ? 2 : 0);
    for (int py = 0; py < g.made.h; py++)
      for (int px = 0; px < g.made.w; px++) {
        const uint8_t col = g.made.px[py * g.made.w + px];
        if (col > 0 && col < 8) c.rect(x0 + px, y0 + py, 1, 1, PAL[col]);
      }
  }
}

void dress(Canvas &c, Kin k, int x, int y, int st, bool bed, int form, bool cool) {
  const Look l = look(k);
  if (st == Baby) y += 2;
  if (st < Grown) form = 0;
  if (!bed) {
    if (form == 2) {  // stays in: a striped jumper
      for (int i = 0; i < 8; i++) c.rect(x - 11 + i / 5, y + 4 + i, 23 - i / 5 * 2, 1, i / 2 % 2 ? WHITE : l.wool);
    } else if (form == 1) {  // goes out: a bag on a strap
      for (int i = 0; i < 14; i++) c.rect(x - 9 + i, y + 2 + i / 2, 2, 2, DARK);
      c.rect(x + 4, y + 7, 9, 7, WOOD);
      c.rect(x + 4, y + 7, 9, 3, DARK);
      c.rect(x + 8, y + 9, 2, 2, YELLOW);
    } else if (st == Pupil) {  // a school bag and a tie
      c.rect(x - 15, y + 1, 5, 10, l.knit);
      c.rect(x - 14, y + 3, 3, 3, l.wool);
      c.rect(x - 2, y + 5, 5, 2, l.wool);
      c.rect(x - 1, y + 7, 3, 4, l.wool);
      c.rect(x, y + 11, 1, 1, l.wool);
    } else if (st == Teen) {  // a hoodie
      c.rect(x - 10, y + 6, 21, 3, l.wool);
      c.rect(x - 8, y + 9, 17, 2, l.knit);
      for (int s : {-2, 2}) c.rect(x + s, y + 6, 1, 4, WHITE);
    } else if (st >= Toddler) {  // a scarf
      c.rect(x - 10, y + 5, 21, 3, l.wool);
      c.rect(x - 9, y + 8, 19, 1, l.knit);
      c.rect(x + 5, y + 8, 4, 6, l.wool);
      c.rect(x + 5, y + 14, 4, 1, l.knit);
    }
  }
  if (bed) {  // nightcap
    for (int i = 0; i < 9; i++) c.rect(x - 7 + i, y - 8 - i, 15 - i * 3 / 2, 1, C(0x5b78d8));
    c.rect(x - 8, y - 8, 17, 3, WHITE);
    c.oval(x + 7, y - 15, 2, 2, WHITE);
  } else if (form == 1) {  // a wide brim
    c.oval(x, y - 12, 7, 5, l.wool);
    c.rect(x - 7, y - 11, 15, 2, WHITE);
    c.rect(x - 14, y - 9, 29, 2, l.wool);
    c.rect(x - 12, y - 7, 25, 1, l.knit);
  } else if (st >= Grown) {
    if (form == 2) for (int e : {-10, 8}) c.rect(x + e, y - 8, 3, 8, l.wool);  // over the ears
    c.oval(x, y - 10, 8, 4, l.wool);
    c.rect(x - 9, y - 9, 19, 3, l.knit);
    c.oval(x, y - 15, 2, 2, WHITE);
  } else if (st == Teen) {  // headphones
    for (int i = -9; i <= 9; i++) c.rect(x + i, y - 5 - std::lround(8 * std::sqrt(1 - i * i / 100.f)), 1, 2, INK);
    for (int s : {-1, 1}) { c.rect(x + s * 12 - 2, y - 6, 5, 7, l.wool); c.rect(x + s * 12 - 1, y - 5, 3, 5, l.knit); }
  } else if (st == Pupil) {  // a cap with a peak
    c.oval(x, y - 10, 8, 3, l.wool);
    c.rect(x - 8, y - 9, 17, 2, l.wool);
    c.rect(x + 3, y - 8, 10, 2, l.knit);
    c.rect(x - 1, y - 12, 3, 2, WHITE);
  }
  if (st == Elder && !bed) {  // glasses, and a white moustache
    if (!cool) {  // off when the dark ones come
      for (int s : {-5, 5}) {
        c.rect(x + s - 3, y - 6, 7, 1, DARK);
        c.rect(x + s - 3, y + 1, 7, 1, DARK);
        c.rect(x + s - 3, y - 5, 1, 6, DARK);
        c.rect(x + s + 3, y - 5, 1, 6, DARK);
      }
      c.rect(x - 1, y - 3, 3, 1, DARK);
    }
    for (int s : {-1, 1}) { c.oval(x + s * 4, y + 3, 4, 1, WHITE); c.rect(x + s * 7 - 1, y + 2, 2, 1, WHITE); }
  }
}

void egg(Canvas &c, Kin k, int x, int y, int r) {  // both show: whose egg, and the coat inside
  const Look l = look(k);
  const int coat = k % COATS;
  auto half = [&](int j) {  // narrower on top
    const float s = std::sqrt(std::max(0.f, 1.f - float(j * j) / (r * r)));
    return int(std::lround(s * r * (j < 0 ? .72f + .06f * j / r : .78f)));
  };
  for (int j = -r; j <= r; j++) c.rect(x - half(j), y + j, half(j) * 2 + 1, 1, coat == 2 && j > r / 2 ? WHITE : l.shell);
  if (k / COATS == 6)  // the bee's has bands
    for (int b : {-r / 2, 0, r / 2}) for (int j = b; j < b + r / 6; j++) c.rect(x - half(j), y + j, half(j) * 2 + 1, 1, l.spot);
  c.oval(x - r / 4, y - r / 3, r / 6, r / 7, l.spot);
  c.oval(x + r / 3, y + r / 8, r / 5, r / 6, l.spot);
  c.oval(x - r / 5, y + r / 2, r / 7, r / 8, l.spot);
  if (coat == 1) {
    c.oval(x + r / 5, y - r / 2, r / 8, r / 8, l.spot);
    c.oval(x - r / 2, y + r / 8, r / 8, r / 8, l.spot);
    c.oval(x + r / 4, y + r * 2 / 3, r / 9, r / 9, l.spot);
  }
  if (coat == GOLDEN) sparkle(c, x + r / 2, y - r / 2);
}
}  // namespace draw
