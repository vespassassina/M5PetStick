#include "draw.h"
#include "feast.h"
#include "font.h"
#include <cmath>
// Where he goes: the bottom button's pictures, school, space.
namespace draw {
void go_icon(Canvas &c, Go what, int x, int y) {
  switch (what) {
    case Go::Door: cottage(c, x, y); break;
    case Go::Boat: boat(c, x - 1, y + 2, 8, 1); break;
    case Go::Dance: note(c, x - 1, y, C(0xff9fc8)); break;
    case Go::Fish: fish(c, x, y, 1, 1); break;
    case Go::School:  // a book
      for (int s : {-1, 1}) { c.rect(s > 0 ? x + 1 : x - 7, y - 4, 7, 9, WHITE); for (int i : {-2, 0, 2}) c.rect(s > 0 ? x + 2 : x - 6, y + i, 5, 1, C(0x9fb0d8)); }
      c.rect(x - 8, y + 5, 17, 2, RED);
      break;
    case Go::Space:
      c.oval(x, y - 1, 3, 6, WHITE);
      c.rect(x - 5, y + 2, 2, 4, RED); c.rect(x + 4, y + 2, 2, 4, RED);
      c.rect(x - 1, y - 3, 3, 3, C(0x55c4e8)); c.rect(x - 1, y + 6, 3, 2, C(0xff9a35));
      break;
    case Go::Buddy:  // Claude's spark
      c.rect(x - 1, y - 7, 3, 15, C(0xd97757)); c.rect(x - 7, y - 1, 15, 3, C(0xd97757));
      for (int i = -5; i <= 4; i++) { c.rect(x + i, y + i, 2, 2, C(0xd97757)); c.rect(x + i, y - i - 1, 2, 2, C(0xd97757)); }
      break;
    case Go::Album:  // two polaroids
      c.rect(x - 8, y - 7, 13, 14, C(0xc9c2b4)); c.rect(x - 4, y - 5, 13, 14, WHITE);
      c.rect(x - 2, y - 3, 9, 8, C(0x8bd3f7)); c.rect(x - 2, y + 2, 9, 3, C(0x68b946)); c.rect(x + 3, y - 2, 3, 3, YELLOW);
      break;
    case Go::Holiday:  // a little globe (long trips)
      c.oval(x, y - 1, 7, 7, C(0x3a9bd9));
      c.oval(x - 2, y - 3, 3, 2, C(0x5ec250));
      c.oval(x + 2, y + 1, 3, 3, C(0x5ec250));
      c.rect(x - 3, y + 6, 7, 1, YELLOW);
      c.rect(x - 1, y + 5, 3, 2, YELLOW);
      break;
    case Go::Shop:
      shell_icon(c, x, y);
      break;
    case Go::Wardrobe:  // a coat hanger
      c.rect(x - 1, y - 6, 2, 3, WOOD); c.rect(x, y - 7, 2, 1, WOOD);
      for (int i = 0; i < 7; i++) { c.rect(x - i, y - 3 + i / 2, 2, 1, WOOD); c.rect(x + i - 1, y - 3 + i / 2, 2, 1, WOOD); }
      c.rect(x - 7, y + 1, 15, 2, WOOD);
      break;
    case Go::Village:  // striped café awning & doorway
      for (int i = 0; i < 4; i++) c.rect(x - 8 + i * 4, y - 6, 2, 4, C(0x2e8b57)), c.rect(x - 6 + i * 4, y - 6, 2, 4, WHITE);
      c.rect(x - 7, y - 2, 15, 9, C(0xf0dcb8));
      c.rect(x - 2, y + 1, 5, 6, WOOD);
      break;
    case Go::Play:  // game pad
      c.rect(x - 8, y - 4, 17, 9, C(0x3a4366));
      c.rect(x - 6, y - 1, 5, 2, WHITE); c.rect(x - 4, y - 3, 2, 6, WHITE);  // d-pad
      c.oval(x + 3, y + 1, 2, 2, RED); c.oval(x + 6, y - 1, 2, 2, YELLOW);
      break;
    case Go::Ride:  // skateboard
      c.rect(x - 8, y + 1, 17, 3, C(0xe06a3b));
      c.oval(x - 5, y + 5, 2, 2, WHITE); c.oval(x + 5, y + 5, 2, 2, WHITE);
      break;
    case Go::Visit:  // friend's house with heart
      cottage(c, x, y + 1);
      c.oval(x + 5, y - 5, 3, 3, C(0xff6fa8));
      break;
    case Go::Activity:  // compass / outing star for 24 daily & fun activities
      c.oval(x, y, 7, 7, YELLOW);
      c.oval(x, y, 5, 5, C(0x3b477d));
      c.rect(x - 1, y - 4, 2, 8, RED);
      c.rect(x - 4, y - 1, 8, 2, WHITE);
      break;
    default: fun_icon(c, what, x, y); break;
  }
}

void schoolhouse(Canvas &c, int x, bool n) {
  const uint16_t wall = n ? C(0x5a2c30) : C(0xc9503f), trim = n ? C(0x7f88a8) : WHITE, roof = n ? C(0x2a2f48) : C(0x4a5575), pane = n ? C(0x27315e) : C(0xbfeaff);
  c.rect(x - 5, 46, 11, 14, trim);  // the bell
  c.rect(x - 3, 49, 7, 9, n ? C(0x1b2140) : C(0x8fb8d8));
  c.oval(x, 54, 2, 3, n ? C(0x8a7a30) : YELLOW);
  for (int i = 0; i < 7; i++) c.rect(x - i, 40 + i, i * 2 + 1, 1, roof);
  for (int i = 0; i < 12; i++) c.rect(x - 14 - i, 58 + i, 29 + i * 2, 1, roof);
  c.rect(x - 22, 70, 45, 30, wall);
  c.rect(x - 22, 70, 45, 2, trim);
  for (int s : {-15, 15}) { c.rect(x + s - 5, 77, 11, 13, trim); c.rect(x + s - 4, 78, 9, 11, pane); c.rect(x + s, 78, 1, 11, trim); c.rect(x + s - 4, 83, 9, 1, trim); }
  c.rect(x - 6, 80, 13, 20, trim);
  c.rect(x - 5, 82, 11, 18, n ? C(0x2c2016) : WOOD);
  c.rect(x + 3, 91, 2, 2, YELLOW);
}

void rocket(Canvas &c, int x, int y, int flame, Kin who, float t, int st, Kin with) {
  const uint16_t hull = C(0xf2f5fb), side = C(0xc3ccdf);
  for (int i = 0; i < flame; i++) {
    const int w = std::max(0, 7 - i * 7 / flame) + int(t * 20 + i) % 2;
    c.rect(x - w, y - 3 + i, w * 2 + 1, 1, i < flame / 3 ? WHITE : i < flame * 2 / 3 ? YELLOW : C(0xff7a2e));
  }
  for (int s : {-1, 1}) for (int i = 0; i < 16; i++) { const int w = 3 + i / 2; c.rect(s > 0 ? x + 11 : x - 11 - w, y - 18 + i, w + 1, 1, RED); }
  c.rect(x - 6, y - 6, 13, 4, C(0x59627a));
  for (int i = 0; i < 48; i++) {  // a round nose, a fat middle
    const int w = std::lround(15 * std::sqrt(1 - std::pow((i - 30) / 31.f, 2)));
    c.rect(x - w, y - 52 + i, w * 2 + 1, 1, i < 11 ? RED : hull);
    if (i >= 11) c.rect(x + w - 3, y - 52 + i, 3, 1, side);
  }
  const int cy = y - 27;  // the window
  c.oval(x, cy, 12, 12, C(0x59627a));
  c.oval(x, cy, 10, 10, C(0x8fd3f4));
  if (who == NOBODY) { c.rect(x - 5, cy - 6, 3, 5, WHITE); return; }
  const Canvas was = c;
  c.x0 = std::max(was.x0, x - 10); c.x1 = std::min(was.x1, x + 11);
  c.y0 = std::max(was.y0, cy - 10); c.y1 = std::min(was.y1, cy + 11);
  if (with == NOBODY) creature(c, who, x, cy + 3, false, false, true, t, 0, Face::Smile, st);
  else { little(c, with, x - 5, cy + 9, 1, false, false, 0, t + 1); little(c, who, x + 5, cy + 9, 1, false, false, 0, t); }  // both look out
  for (int j = -10; j <= 10; j++) {  // the frame over his corners
    const int w = std::lround(10 * std::sqrt(1 - j * j / 100.f));
    c.rect(x - 10, cy + j, 10 - w, 1, C(0x59627a));
    c.rect(x + w + 1, cy + j, 10 - w, 1, C(0x59627a));
  }
  c = was;
}

void pasts(Canvas &c, const Game &g, int cam) {
  for (int i = 0; i < g.l.pasts && i < PAST; i++) {
    const uint16_t col = look(g.l.past[i]).body == C(0x3a4a6a) ? C(0x8fa8e0) : look(g.l.past[i]).body;
    const int x = 22 + (i * 47) % 170 - cam / 40, y = 14 + (i * 19) % 38, r = std::fmod(g.t + i * 1.7f, 5.f) < .5f ? 4 : 2;
    c.rect(x - r, y, r * 2 + 1, 1, col);
    c.rect(x, y - r, 1, r * 2 + 1, col);
    c.rect(x - 1, y - 1, 3, 3, col);
    c.rect(x, y, 1, 1, WHITE);
  }
}

static void school(Canvas &c, const Game &g) {
  c.rect(0, 0, W, 100, C(0xf5e3c0));
  for (int x = 4; x < W; x += 18) c.rect(x, 0, 2, 96, C(0xecd5a8));
  c.rect(0, 94, W, 4, PALE);
  c.rect(0, 98, W, H - 98, C(0xb07a45));
  for (int y = 106; y < H; y += 10) c.rect(0, y, W, 1, C(0x96642f));
  c.rect(6, 6, 158, 74, WOOD);
  c.rect(9, 9, 152, 68, C(0x2f5e4a));
  c.rect(20, 78, 14, 3, WHITE);  // chalk
  auto heap = [&](int n, int x) {  // three in a row
    for (int i = 0; i < n; i++) apple(c, x + i % 3 * 15, 43 - (n - 1) / 3 * 9 + i / 3 * 18);
  };
  heap(g.some, 24);
  heap(g.more, 112);
  c.rect(78, 42, 13, 3, WHITE);
  if (!g.minus) c.rect(83, 37, 3, 13, WHITE);
  const int right = answer(g);
  for (int i = 0; i < 2; i++) {  // two cards, by the two buttons
    const int v = i ? g.bottom : g.top, y = i ? 50 : 14;
    const bool yes = g.told > 0 && v == right;
    c.rect(180, y - 2, 50, 32, yes ? C(0x3f9f4a) : C(0x59627a));
    c.rect(182, y, 46, 28, yes ? C(0xd8ffd0) : WHITE);
    number(c, v, v > 9 ? 2 : 1, 205 - (v > 9 ? 14 : 6), y + 4, 4, INK);
    if (g.told <= 0) for (int k = 0; k < 5; k++) c.rect(205 - k, i ? y + 37 - k : y - 11 + k, k * 2 + 1, 1, C(0xd8483b));
  }
  const int hop = g.told > 0 && g.good ? std::abs(int(7 * std::sin(g.t * 9))) : 0;
  c.oval(60, 125, 13, 2, C(0x8a5629));
  const Face f = g.told > 0 ? (g.good ? Face::Smile : Face::No) : Face::Normal;
  creature(c, kin(g), 60, 113 - hop, false, false, g.told > 0 && !g.good, g.t, g.told > 0 ? 0 : 1, f, me(g));
  dress(c, kin(g), 60, 113 - hop, stage(g), false, g.form);
  // Classmates at desks beside him (GA1)
  for (int i = 0; i < 2; i++) {
    const int cx = 108 + i * 38;
    const street::Mate m = street::classmate(g, i);
    creature(c, m.kin, cx, 115, false, false, int(g.t * 2 + i) % 5 == 0, g.t + i, -1, Face::Normal, stage(g));
  }
  if (g.told > 0 && g.good) for (int i = 0; i < 4; i++) if (int(g.t * 6 + i) % 3) sparkle(c, 34 + i * 17, 88 - i % 2 * 6);
  for (int i = 0; i < 3; i++) {  // what he got so far
    const bool won = i < g.right;
    if (won) keepsake(c, Keep::Star, 160 + i * 20, 126);
    else c.oval(160 + i * 20, 120, 2, 2, C(0x8a5629));
  }
}

static void space(Canvas &c, const Game &g, const Input &in) {
  const float up = std::max(0.f, g.scene_t - 3), high = up * up * 26;  // how far he is
  const int h = int(high), st = stage(g);
  auto mix = [&](int from, int to) { return from + int((to - from) * std::min(1.f, up / 3.5f)); };
  const bool n = light(in).n;
  const uint32_t air = n ? 0x141a3a : 0x8fd3f4;
  const uint16_t now = C(uint32_t(mix(air >> 16, 0x0a) << 16 | mix(air >> 8 & 255, 0x0c) << 8 | mix(air & 255, 0x24)));
  c.rect(0, 0, W, H, now);
  if (n || up > 1.5f)
    for (int i = 0; i < 60; i++) c.rect((i * 67) % W, (i * 41 + h / 3) % H, 1, 1 + int(std::min(5.f, up)), C(0xcfd6ff));
  pasts(c, g, 0);
  if (!n) for (int i = 0; i < 5; i++) { const int y = 20 + i * 17 + h / 2; if (y < H + 20) c.oval(20 + i * 53, y, 16, 5, WHITE); }
  if (h < 200) {  // the island stays
    c.rect(0, 100 + h, W, H, n ? C(0x10305c) : C(0x2a9fd6));
    c.oval(W / 2, 122 + h, 130, 20, n ? C(0x6e6650) : C(0xf2d791));
    c.oval(W / 2, 118 + h, 112, 16, n ? C(0x2a5238) : C(0x69b84a));
    cottage(c, 52, 104 + h);
  }
  const float far = std::clamp((up - 4) / 2, 0.f, 1.f);  // then he is a star
  const int x = W / 2 + int(g.scene_t < 3 ? 0 : 2 * std::sin(g.t * 30) * (1 - far)), y = 112 - int(std::min(20.f, up * 8)) - int(far * 50);
  if (far < .55f) rocket(c, x, y, up > 0 ? 20 : 0, kin(g), g.t, st, mated(g) ? g.l.sweet : NOBODY);
  else {
    const int r = 9 - int(far * 6), sy = 40;
    const uint16_t col = look(kin(g)).body;
    c.rect(W / 2 - r, sy, r * 2 + 1, 1, col);
    c.rect(W / 2, sy - r, 1, r * 2 + 1, col);
    c.rect(W / 2 - 1, sy - 1, 3, 3, WHITE);
  }
  if (up == 0) digit(c, 3 - std::min(2, int(g.scene_t)), 28, 24, 8, WHITE);
  if (up > 0 && up < 1.5f) for (int i = 0; i < 10; i++) c.oval(W / 2 - 60 + i * 13, 112 + i % 3 * 4, 9 + int(up * 6), 6 + int(up * 3), C(0xe6ebf5));
}

static void shop_draw(Canvas &c, const Game &g, const Input &in) {
  // Striped beach stall backdrop
  c.rect(0, 0, W, H, C(0x7ac3ef));
  for (int x = 0; x < W; x += 24) c.rect(x, 0, 12, 22, RED), c.rect(x + 12, 0, 12, 22, WHITE);
  c.rect(0, 22, W, 3, WOOD);
  c.rect(0, 96, W, H - 96, C(0xf2d791));
  // Balance at top right
  c.rect(164, 28, 70, 20, NAVY);
  shell_icon(c, 176, 38);
  number(c, g.shop.shells, 4, 188, 33, 2, YELLOW);
  int items[shop::SHELF];
  const int n = shop::shelf(g, in, items);
  const int id = n > 0 ? items[g.shop_idx % n] : -1;
  const bool open = id >= 0 && shop::unlocked(g, id);
  const bool afford = id >= 0 && open && g.shop.shells >= shop::item(id).price;
  // Pet tries it on live!
  const int px = 110, py = 84;
  creature(c, kin(g), px, py, false, false, false, g.t, 0, g.refuse > 0 ? Face::No : Face::Smile, me(g));
  dress(c, kin(g), px, py, stage(g), false, g.form);
  wear_all(c, g, px, py, false);
  if (id >= 0 && open) wear_item(c, id, px, py, stage(g));
  // Price plate at bottom
  c.rect(64, 108, 112, 22, NAVY);
  if (id >= 0) {
    shell_icon(c, 82, 119);
    number(c, shop::item(id).price, 3, 98, 114, 2, !open ? C(0x7c88ad) : afford ? C(0x69d84a) : C(0x9fb0c8));
    if (!open) c.rect(152, 114, 10, 10, C(0x7c88ad));  // lock mark
  }
}

static void wardrobe_draw(Canvas &c, const Game &g) {
  c.rect(0, 0, W, H, C(0x4a3423));
  c.rect(18, 14, 204, 106, C(0x7a5436));
  c.rect(24, 20, 192, 94, C(0xf5e3c0));
  int owned[shop::ITEMS], n = 0;
  for (int i = 0; i < shop::ITEMS; i++) if (shop::owns(g, i)) owned[n++] = i;
  const int id = n > 0 ? owned[g.shop_idx % n] : -1;
  const bool worn = id >= 0 && g.shop.worn[shop::item(id).slot] == uint8_t(id);
  const int px = 120, py = 82;
  creature(c, kin(g), px, py, false, false, false, g.t, 0, Face::Smile, me(g));
  dress(c, kin(g), px, py, stage(g), false, g.form);
  wear_all(c, g, px, py, false);
  if (id >= 0) {
    c.rect(86, 104, 68, 22, worn ? YELLOW : NAVY);
    c.rect(88, 106, 64, 18, NAVY);
    wear_item(c, id, 120, 122, Grown);
  }
}

static void village_draw(Canvas &c, const Game &g, const Input &in) {
  const Light o = light(in);
  const int cam = std::clamp(int(g.village_x) - W / 2, 0, int(street::STREET_W) - W);
  auto sx = [&](float wx) { return int(wx) - cam; };
  sky(c, g, in, cam, o.n, o.dusk, 180, 96);
  // Cobblestone street
  c.rect(0, 96, W, H - 96, o.n ? C(0x3a374a) : C(0xc2b29b));
  for (int i = 0; i < 24; i++) c.rect(((i * 37 - cam) % 260 + 260) % 260 - 10, 102 + (i * 11) % 30, 10, 3, o.n ? C(0x4b475e) : C(0xab9a83));
  // Café (green striped awning + steaming cup)
  const int cx = sx(street::CAFE);
  c.rect(cx - 32, 46, 64, 50, o.n ? C(0x52463a) : C(0xf5e6c8));
  for (int i = 0; i < 8; i++) c.rect(cx - 34 + i * 8, 42, 4, 8, C(0x2e8b57)), c.rect(cx - 30 + i * 8, 42, 4, 8, WHITE);
  c.rect(cx - 24, 58, 18, 16, o.n ? YELLOW : C(0xbfeaff));
  c.rect(cx + 4, 64, 16, 32, WOOD);
  c.rect(cx - 6, 30, 12, 10, WHITE);  // cup sign
  c.rect(cx - 3, 25, 2, 4, WHITE); c.rect(cx + 1, 24, 2, 5, WHITE);
  // Bakery (warm bread shopfront)
  const int bx = sx(street::BAKERY);
  const bool bread_open = street::open_now(in, street::AtBakery);
  c.rect(bx - 30, 48, 60, 48, o.n ? C(0x4d3428) : C(0xd99b66));
  for (int i = 0; i < 6; i++) c.rect(bx - 32 + i * 10, 44, 5, 7, C(0xc9503f)), c.rect(bx - 27 + i * 10, 44, 5, 7, C(0xfff0c2));
  c.rect(bx - 20, 60, 22, 14, bread_open ? C(0xffe17d) : C(0x4f556e));
  c.rect(bx + 8, 66, 14, 30, WOOD);
  // Fruit stall
  const int fx = sx(street::FRUIT);
  c.rect(fx - 26, 74, 52, 22, WOOD);
  c.rect(fx - 26, 54, 3, 22, WOOD); c.rect(fx + 23, 54, 3, 22, WOOD);
  for (int i = 0; i < 5; i++) c.rect(fx - 28 + i * 11, 50, 6, 6, C(0x4fae4a)), c.rect(fx - 22 + i * 11, 50, 5, 6, YELLOW);
  for (int i = 0; i < 3; i++) c.oval(fx - 14 + i * 14, 72, 5, 3, i == 0 ? RED : i == 1 ? YELLOW : C(0x69d84a));
  // Village Square: stone fountain + classmates + folk of the hour
  const int qx = sx(street::SQUARE);
  c.oval(qx, 92, 24, 7, o.n ? C(0x525a75) : C(0xb8c2d6));
  c.oval(qx, 90, 19, 5, o.n ? C(0x28568a) : C(0x6ec7f2));
  c.rect(qx - 2, 74, 4, 16, o.n ? C(0x525a75) : C(0xb8c2d6));
  c.oval(qx, 72 - int(std::fabs(std::sin(g.t * 5)) * 4), 4, 3, C(0xc8f0ff));
  const street::Folk folk = street::folk_now(in);
  if (folk != street::Nobody) {
    for (int i = 0; i < 2; i++) {
      const street::Mate m = street::classmate(g, i);
      creature(c, m.kin, qx + (i ? 32 : -34), 104, false, false, false, g.t + i, i ? -1 : 1, Face::Smile, stage(g));
    }
    if (folk == street::Musician) {  // dusk musician with floating notes
      guitar(c, qx + 48, 102);
      note(c, qx + 46, 82 - int(std::fmod(g.t * 14, 16.f)), YELLOW);
    }
  }
  // Shop door at far right
  const int dx = sx(street::DOOR_SHOP);
  c.rect(dx - 24, 52, 48, 44, o.n ? C(0x4a382c) : C(0xf0dcb8));
  for (int i = 0; i < 6; i++) c.rect(dx - 26 + i * 8, 48, 4, 7, RED), c.rect(dx - 22 + i * 8, 48, 4, 7, WHITE);
  c.rect(dx - 8, 66, 16, 30, WOOD);
  shell_icon(c, dx, 38);
  const Feasting f = feasting(in);
  feast_street(c, f.which, f.up, cx, bx, fx, qx, dx, g.t);
  // Our pet walking the street!
  const int px = sx(g.village_x), py = 106;
  creature(c, kin(g), px, py, false, g.moving, g.talk > 0, g.t, g.dir, g.heart > 0 ? Face::Smile : Face::Normal, me(g));
  dress(c, kin(g), px, py, stage(g), false, g.form);
  wear_all(c, g, px, py, false);
  if (g.heart > 0) heart(c, px, py - 28);
  if (g.emote_t > 0) says(c, g, px, 48);
  // Balance pill in corner
  c.rect(172, 6, 62, 18, NAVY);
  shell_icon(c, 183, 15);
  number(c, g.shop.shells, 4, 194, 10, 2, YELLOW);
}

static void helmet(Canvas &c, int x, int y) {  // safety helmet: always on during rides!
  c.oval(x, y - 11, 10, 6, C(0x3a9bd9));
  c.rect(x - 10, y - 10, 21, 2, YELLOW);
  c.rect(x - 5, y - 14, 11, 2, WHITE);
}

static void arcade_draw(Canvas &c, const Game &g, const Input &in) {
  const arcade::State &s = g.arcade;
  const Light o = light(in);
  c.rect(0, 0, W, H, o.n ? C(0x161c3d) : C(0x88ccf2));  // full sky clear
  sky(c, g, in, int(s.t * 14), o.n, o.dusk, 190, s.kind == arcade::Hop ? H : 108);
  if (s.kind == arcade::Catch) {
    c.rect(0, 108, W, H - 108, o.n ? C(0x2a5238) : C(0x69b84a));
    for (const auto &ob : s.obj) if (ob.on) {
      if (ob.kind == 0) apple(c, int(ob.x), int(ob.y));
      else { c.oval(int(ob.x), int(ob.y), 5, 5, ob.kind == 1 ? YELLOW : C(0xff8020)); c.rect(int(ob.x), int(ob.y) - 7, 2, 3, C(0x3f8f34)); }
    }
    creature(c, kin(g), int(s.px), int(s.py), false, true, false, g.t, g.dir, Face::Smile, me(g));
    c.rect(int(s.px) - 10, int(s.py) - 2, 21, 7, WOOD);  // basket
    c.rect(int(s.px) - 9, int(s.py) - 1, 19, 2, C(0xd99b66));
  } else if (s.kind == arcade::Hop) {
    for (const auto &ob : s.obj) if (ob.on) {
      c.oval(int(ob.x), int(ob.y), 20, 6, WHITE);
      c.oval(int(ob.x) + 6, int(ob.y) - 4, 10, 5, WHITE);
    }
    creature(c, kin(g), int(s.px), int(s.py), false, true, false, g.t, g.dir, Face::Smile, me(g));
  } else {  // Runner on skateboard
    c.rect(0, 108, W, H - 108, o.n ? C(0x3a374a) : C(0xc2b29b));
    for (const auto &ob : s.obj) if (ob.on) {
      c.rect(int(ob.x) - 5, int(ob.y) - 6, 11, 10, ob.kind ? RED : C(0x6e7894));
      c.rect(int(ob.x) - 4, int(ob.y) - 3, 9, 2, WHITE);
    }
    const int px = int(s.px), py = int(s.py);
    c.rect(px - 14, py + 9, 29, 3, C(0xe06a3b));
    c.oval(px - 8, py + 13, 2, 2, WHITE); c.oval(px + 8, py + 13, 2, 2, WHITE);
    creature(c, kin(g), px, py, false, true, false, g.t, 1, s.stumble > 0 ? Face::No : Face::Smile, me(g));
    helmet(c, px, py);
  }
  c.rect(182, 6, 52, 18, NAVY);
  number(c, s.score, 3, 192, 10, 2, YELLOW);
}

static void ride_draw(Canvas &c, const Game &g, const Input &in) {
  const ride::State &r = g.ride;
  const Light o = light(in);
  const int scroll = int(r.dist);
  sky(c, g, in, scroll / 3, o.n, o.dusk, 190, 74);
  // Ocean & shore path
  c.rect(0, 74, W, 24, o.n ? C(0x10305c) : C(0x2a9fd6));
  for (int i = 0; i < 16; i++) c.rect(((i * 39 - scroll / 2) % 256 + 256) % 256 - 8, 78 + (i * 11) % 16, 8, 1, o.n ? C(0x2b5288) : C(0x7fd0ee));
  c.rect(0, 98, W, H - 98, o.n ? C(0x3a374a) : C(0xd9c7a3));
  for (int i = 0; i < 10; i++) c.rect(((i * 48 - scroll) % 260 + 260) % 260 - 10, 114, 16, 2, WHITE);  // road dashes
  const int px = 86, py = int(r.y);
  // Scooter headlight beam at night!
  if (r.headlight) {
    for (int i = 0; i < 70; i++) c.rect(px + 18 + i, py - 2 - i / 5, 1, 6 + i / 3, C(0xffe88a));
  }
  // Wheels
  if (r.wheel == ride::Skateboard) {
    c.rect(px - 16, py + 9, 33, 3, C(0xe06a3b));
    c.oval(px - 9, py + 13, 3, 3, WHITE); c.oval(px + 9, py + 13, 3, 3, WHITE);
  } else if (r.wheel == ride::Bicycle) {
    c.oval(px - 14, py + 10, 7, 7, INK); c.oval(px - 14, py + 10, 4, 4, WHITE);
    c.oval(px + 14, py + 10, 7, 7, INK); c.oval(px + 14, py + 10, 4, 4, WHITE);
    c.rect(px - 14, py + 4, 28, 2, RED);
    c.rect(px + 10, py - 6, 2, 16, RED); c.rect(px + 8, py - 7, 7, 2, INK);
  } else if (r.wheel == ride::Motorbike) {  // sleek red motorbike
    c.oval(px - 15, py + 11, 6, 6, INK); c.oval(px - 15, py + 11, 3, 3, WHITE);
    c.oval(px + 15, py + 11, 6, 6, INK); c.oval(px + 15, py + 11, 3, 3, WHITE);
    c.rect(px - 14, py + 3, 28, 7, RED);
    c.rect(px + 10, py - 4, 4, 10, C(0x3a4366));
    c.rect(px + 14, py - 2, 3, 4, YELLOW);
  } else if (r.wheel == ride::Jeep) {  // rugged green shore jeep
    c.rect(px - 22, py - 2, 46, 13, C(0x3f8f34));
    c.rect(px - 20, py - 12, 3, 12, C(0x2a3350)); c.rect(px + 6, py - 12, 3, 12, C(0x2a3350));
    c.rect(px - 20, py - 12, 29, 2, C(0x2a3350));  // roll bar
    c.rect(px - 25, py, 4, 9, INK);  // spare tire
    c.oval(px - 13, py + 12, 6, 6, INK); c.oval(px - 13, py + 12, 3, 3, WHITE);
    c.oval(px + 14, py + 12, 6, 6, INK); c.oval(px + 14, py + 12, 3, 3, WHITE);
  } else {  // Electric scooter
    c.rect(px - 14, py + 9, 28, 3, C(0x2a3350));
    c.rect(px + 11, py - 8, 3, 18, C(0x2a3350));
    c.rect(px + 8, py - 9, 8, 2, YELLOW);
    c.oval(px - 11, py + 13, 3, 3, INK); c.oval(px + 11, py + 13, 3, 3, INK);
  }
  creature(c, kin(g), px, py - (r.trick > 0 ? 4 : 0), false, true, false, g.t, 1, Face::Smile, me(g));
  helmet(c, px, py - (r.trick > 0 ? 4 : 0));  // helmet on, always!
  if (r.bell > 0) note(c, px + 18, py - 16, YELLOW);
}

static void friend_house_draw(Canvas &c, const Game &g) {
  const street::Mate m = street::classmate(g, 0);
  c.rect(0, 0, W, 98, C(0xf0e4d0));
  c.rect(0, 98, W, H - 98, C(0xb07a45));
  c.rect(92, 22, 56, 36, C(0x88ccf2));  // window
  c.rect(90, 20, 60, 2, WOOD); c.rect(90, 58, 60, 2, WOOD);
  c.rect(100, 88, 40, 12, WOOD);        // tea table
  c.rect(112, 82, 6, 6, WHITE); c.rect(122, 82, 6, 6, WHITE);  // two teacups
  creature(c, kin(g), 74, 102, false, false, false, g.t, 1, Face::Smile, me(g));
  dress(c, kin(g), 74, 102, stage(g), false, g.form);
  wear_all(c, g, 74, 102, false);
  creature(c, m.kin, 166, 102, false, false, true, g.t + 1, -1, Face::Smile, stage(g));
  if (g.heart > 0 || int(g.t * 2) % 3 == 0) heart(c, 120, 68);
}

static void place_draw(Canvas &c, const Game &g, const Input &in) {  // Sprint 18: walk in Paris, Rome, Pisa
  const Light o = light(in);
  const place::State &w = g.walk;
  const int city = w.id == place::Pisa ? CITIES : int(w.id);
  c.rect(0, 0, W, H, o.n ? C(0x161c3a) : C(0x8fd3f4));
  ground(c, city, o.n);
  const int cam = std::clamp(int(w.x) - W / 2, 0, int(place::PLACE_W) - W);

  if (!w.in_game) {
    // Landmark at far right of the 3-screen walk
    landmark(c, city, int(place::LANDMARK_X) - cam, 98, 86, o.n, g.t);
    // 3 collectible finds along the walk
    for (int i = 0; i < 3; i++) {
      if (!place::found(g, w.id, i)) {
        const int fx = int(place::FIND_X[i]) - cam;
        if (fx > -16 && fx < W + 16) {
          c.oval(fx, 108, 4, 4, YELLOW);
          sparkle(c, fx, 98 - (int(g.t * 4) % 3));
        }
      }
    }
    const int px = int(w.x) - cam, py = 104;
    creature(c, kin(g), px, py, false, g.moving, false, g.t, g.dir, g.cheer > 0 ? Face::Smile : Face::Normal, me(g));
    dress(c, kin(g), px, py, stage(g), false, g.form);
    wear_all(c, g, px, py, false);
  } else if (w.id == place::Paris) {
    // Eiffel Tower stairs mini-game
    for (int i = 0; i < 6; i++) c.rect(70 + i * 16, 110 - i * 14, 24, 5, C(0x8a6242));
    const int px = 120 + int(std::clamp(in.tilt, -1.f, 1.f) * 30.f);
    const int py = 106 - int(w.climb_y * 0.7f);
    c.oval(int(w.bird_x), 66, 6, 3, WHITE);  // passing bird
    creature(c, kin(g), px, py, false, true, false, g.t, 1, Face::Smile, me(g));
    wear_all(c, g, px, py, false);
  } else if (w.id == place::Rome) {
    // Colosseum 3 arches mini-game
    for (int i = 0; i < 3; i++) {
      const int ax = 48 + i * 72;
      c.rect(ax - 22, 42, 44, 62, C(0xe3bf8c));
      c.rect(ax - 12, 62, 24, 42, i == w.arch_lit ? YELLOW : C(0x7a5236));
      if (i == w.arch_pick) c.rect(ax - 15, 106, 30, 4, RED);
    }
    const int px = 48 + int(w.arch_pick) * 72;
    creature(c, kin(g), px, 104, false, false, false, g.t, 0, Face::Smile, me(g));
    wear_all(c, g, px, 104, false);
  } else {
    // Pisa balance mini-game: leaning tower tilts with w.tower_angle
    const int shift = int(w.tower_angle * 0.8f);
    for (int tier = 0; tier < 6; tier++) {
      const int tx = 120 - 16 + (shift * tier) / 5;
      c.rect(tx, 94 - tier * 12, 32, 11, tier % 2 ? WHITE : C(0xd6ccb8));
    }
    creature(c, kin(g), 120 + shift / 2, 104, false, false, false, g.t, 0, Face::Smile, me(g));
    wear_all(c, g, 120 + shift / 2, 104, false);
  }

  // Top-left HUD: 3 find stars
  for (int i = 0; i < 3; i++) {
    const uint16_t col = place::found(g, w.id, i) ? YELLOW : C(0x3b477d);
    c.rect(10 + i * 12, 10, 8, 8, col);
  }
}

static void cave_draw(Canvas &c, const Game &g) {  // Sprint 19: top-down procedural cave
  const cave::State &st = g.cave;
  const cave::Room &rm = st.map.r[st.room];
  c.rect(0, 0, W, H, INK);
  const int oy = 7;  // 7px HUD bar on top
  for (int y = 0; y < cave::GH; y++) {
    for (int x = 0; x < cave::GW; x++) {
      const int sx = x * 16, sy = oy + y * 16;
      const uint8_t t = st.tiles[y][x];
      c.rect(sx, sy, 16, 16, t == cave::Wall ? st.map.wall_col : st.map.floor_col);
      if (t == cave::Block) {
        c.rect(sx + 2, sy + 2, 12, 12, WOOD);
        c.rect(sx + 4, sy + 4, 8, 8, st.map.accent_col);
      } else if (t == cave::Key) {
        c.oval(sx + 6, sy + 8, 3, 3, YELLOW);
        c.rect(sx + 8, sy + 7, 6, 2, YELLOW);
        c.rect(sx + 12, sy + 9, 2, 2, YELLOW);
      } else if (t == cave::LockedDoor) {
        c.rect(sx + 1, sy + 1, 14, 14, C(0x8a5a32));
        c.rect(sx + 6, sy + 5, 4, 6, YELLOW);
      } else if (t == cave::Chest) {
        c.rect(sx + 2, sy + 4, 12, 9, C(0xc58a32));
        c.rect(sx + 2, sy + 4, 12, 3, YELLOW);
        c.rect(sx + 7, sy + 7, 2, 3, WHITE);
      }
    }
  }
  if (rm.flags & 1) {
    const int hx = int(st.hopper_x), hy = oy + int(st.hopper_y) - (st.stun_t > 0 ? 0 : std::abs(int(4 * std::sin(g.t * 8))));
    c.oval(hx, hy, 5, 4, st.stun_t > 0 ? C(0x8888aa) : RED);
    c.rect(hx - 2, hy - 1, 1, 1, WHITE); c.rect(hx + 2, hy - 1, 1, 1, WHITE);
  }
  // Top-down pet + optional stick swing
  const int px = int(st.px), py = oy + int(st.py);
  const Look l = look(kin(g));
  c.oval(px, py, 6, 6, l.body);
  c.oval(px, py - 1, 3, 2, l.belly);
  c.rect(px - 2, py - 1, 1, 2, INK); c.rect(px + 2, py - 1, 1, 2, INK);
  if (st.swing_t > 0) c.rect(px + 6, py - 2, 9, 3, WOOD);
  // Top HUD: room dots + key badge
  for (int i = 0; i < st.map.rooms; i++) c.rect(6 + i * 8, 2, 5, 3, i == st.room ? YELLOW : C(0x4a5578));
  if (st.has_key) c.rect(W - 14, 1, 10, 5, YELLOW);
}

static void activity_draw(Canvas &c, const Game &g, const Input &in) {  // 24 mundane, common, fun & uncommon activities
  if (outing(c, g)) return;
  const activity::State &st = g.activity;
  const uint8_t k = st.kind;
  const int anim = int(g.t * 4);
  const bool act = st.action_t > 0.f;
  uint16_t bg = C(0xf0e4d0), floor_c = C(0xb8966a);
  if (k == activity::Snowboarding) { bg = C(0x8fd3f4); floor_c = WHITE; }
  else if (k == activity::PoolParty) { bg = C(0x7ec8f2); floor_c = C(0x28c4d8); }
  else if (k == activity::BusRide || k == activity::Sightseeing || k == activity::ParkWalk || k == activity::FarmersMarket || k == activity::FleaMarket || k == activity::HotAirBalloon) {
    bg = C(0x8fd3f4); floor_c = C(0x69b84a);
  } else if (k == activity::Casino || k == activity::Cinema || k == activity::Karaoke || k == activity::JazzClub || k == activity::Planetarium) {
    bg = C(0x181c3a); floor_c = C(0x3a2648);
  } else if (k == activity::Aquarium) { bg = C(0x143868); floor_c = C(0x222b4f); }
  else if (k == activity::BotanicalGarden) { bg = C(0xd8f4e0); floor_c = C(0x4fae4a); }
  c.rect(0, 0, W, 94, bg);
  c.rect(0, 94, W, H - 94, floor_c);

  int px = 92, py = 102;
  switch (k) {
    case activity::GroceryShop:
      for (int i = 0; i < 3; i++) {
        c.rect(24 + i * 72, 26, 48, 62, C(0xd0c6b4));
        for (int r = 0; r < 3; r++) c.rect(28 + i * 72, 32 + r * 18, 40, 8, (r + i) % 2 ? RED : C(0x4fae4a));
      }
      c.rect(px + 18, 92, 24, 14, C(0x8894a8)); c.oval(px + 22, 109, 3, 3, INK); c.oval(px + 38, 109, 3, 3, INK);
      break;
    case activity::BusRide: {
      c.rect(16, 24, 208, 76, YELLOW); c.rect(16, 62, 208, 8, RED);
      for (int i = 0; i < 4; i++) {
        const int wx = 26 + i * 48;
        c.rect(wx, 32, 36, 24, C(0x8fd3f4));
        const int bx = wx + ((32 - (anim * 4 + i * 11) % 32));
        c.rect(bx, 42, 8, 14, C(0x7d8ca4));
      }
      c.oval(56, 104, 10, 10, INK); c.oval(184, 104, 10, 10, INK);
      py = 56; px = 114;
      break;
    }
    case activity::Library:
      for (int i = 0; i < 4; i++) {
        c.rect(18 + i * 56, 18, 44, 74, WOOD);
        for (int r = 0; r < 4; r++) c.rect(22 + i * 56, 24 + r * 16, 36, 10, (r + i) % 3 == 0 ? RED : (r + i) % 3 == 1 ? C(0x3a9bd9) : C(0x4fae4a));
      }
      c.rect(px + 16, 98, 16, 8, WHITE);
      break;
    case activity::TargetRange: {
      const int tx = 186, ty = 64;
      c.oval(tx, ty, 20, 20, WHITE); c.oval(tx, ty, 14, 14, C(0x3a9bd9));
      c.oval(tx, ty, 8, 8, RED); c.oval(tx, ty, 3, 3, YELLOW);
      if (act) {
        const int dx = 110 + int((0.6f - st.action_t) * 120.f);
        c.rect(dx, ty - 1, 14, 2, YELLOW); c.rect(dx + 12, ty - 2, 4, 4, RED);
        sparkle(c, tx, ty);
      }
      px = 68;
      break;
    }
    case activity::Snowboarding:
      for (int x = 0; x < W; x += 6) c.rect(x, 76 + x / 10, 6, H, WHITE);
      c.rect(px - 18, py + 10, 36, 5, RED);
      for (int i = 0; i < 5; i++) c.rect((i * 47 + anim * 9) % W, (i * 23 + anim * 5) % 90, 2, 2, WHITE);
      if (act) py -= 12;
      break;
    case activity::PoolParty:
      c.rect(0, 74, W, 61, C(0x28c4d8));
      for (int i = 0; i < 6; i++) c.rect((i * 42 + anim * 3) % W, 82 + (i % 3) * 14, 16, 2, C(0x88f0ff));
      c.oval(px, py + 6, 18, 6, C(0xff6fa8));
      c.oval(176, 86 - (act ? 16 : std::abs(anim % 4 - 2) * 3), 8, 8, YELLOW);
      c.rect(172, 82 - (act ? 16 : 0), 8, 8, RED);
      break;
    case activity::Casino:
      c.rect(136, 28, 76, 68, C(0xd8483b)); c.rect(144, 42, 60, 24, WHITE);
      for (int i = 0; i < 3; i++) {
        const int sym = (act ? anim + i : int(st.hits) + i) % 3;
        c.oval(156 + i * 18, 54, 5, 5, sym == 0 ? YELLOW : sym == 1 ? RED : C(0x4fae4a));
      }
      c.rect(212, 46, 6, 22, YELLOW); c.oval(215, act ? 68 : 44, 5, 5, RED);
      px = 76;
      break;
    case activity::Museum:
      c.rect(36, 26, 46, 34, C(0xe0a92e)); c.rect(40, 30, 38, 26, C(0x7ec8f2));
      c.oval(58, 44, 8, 8, YELLOW);
      c.rect(142, 42, 54, 48, C(0xe6dcc6));
      for (int i = 0; i < 5; i++) c.rect(152 + i * 8, 56, 4, 18, WHITE);
      break;
    case activity::Church:
      c.oval(120, 44, 24, 24, C(0x3a4a8a));
      c.oval(120, 44, 16, 16, RED); c.oval(120, 44, 8, 8, YELLOW);
      for (int i = 0; i < 3; i++) c.rect(26 + i * 78, 30, 14, 64, C(0xd6ccb8));
      break;
    case activity::Bowling: {
      for (int i = 0; i < 4; i++) c.rect(176 + i * 9, 82, 5, 16, WHITE);
      const int bx = act ? 116 + int((0.6f - st.action_t) * 100.f) : 114;
      c.oval(bx, 98, 6, 6, INK);
      px = 74;
      break;
    }
    case activity::Karaoke:
    case activity::JazzClub:
      c.oval(120, 100, 56, 10, C(0x4a3878));
      c.rect(144, 72, 3, 28, C(0x9aa4b8)); c.oval(145, 70, 4, 4, WHITE);
      for (int i = 0; i < 3; i++) note(c, 156 + i * 16, 44 - ((anim + i * 2) % 10), i % 2 ? YELLOW : C(0xff6fa8));
      break;
    case activity::HotAirBalloon:
      c.oval(120, 42, 26, 28, RED); c.oval(120, 42, 14, 28, YELLOW);
      c.rect(108, 74, 24, 14, WOOD);
      c.oval(42, 110, 26, 10, WHITE); c.oval(196, 102, 30, 10, WHITE);
      px = 120; py = 78;
      break;
    case activity::Aquarium:
      c.rect(24, 22, 192, 66, C(0x2a8fd6));
      for (int i = 0; i < 4; i++) fish(c, 40 + ((anim * 6 + i * 48) % 160), 36 + i * 12, i % 4, 1);
      break;
    case activity::Planetarium:
    case activity::Astronomy:
      for (int i = 0; i < 16; i++) c.rect((i * 37) % W, 14 + (i * 19) % 72, 2, 2, WHITE);
      c.oval(166, 44, 12, 12, C(0xffa53b)); c.rect(148, 44, 36, 2, YELLOW);
      break;
    case activity::OpenSmileBox:  // cardboard box with smiling arrow face!
      c.rect(140, 62, 52, 36, C(0xc98a4a)); c.rect(136, 56, 60, 8, C(0xdba262));
      for (int i = 0; i < 24; i++) c.rect(154 + i, 80 + (i < 12 ? i / 4 : (24 - i) / 4), 2, 2, INK);
      if (act) sparkle(c, 166, 48);
      break;
    case activity::WorkOnPC:
    case activity::MakeWebsite:
    case activity::MakePCPictures:
    case activity::BuildComputer:
    case activity::SolderElectronics:
    case activity::QuantumPhysics:  // desk with glowing monitor / PCB / blackboard
      c.rect(132, 76, 84, 20, WOOD);
      c.rect(148, 36, 52, 34, INK); c.rect(152, 40, 44, 26, k == activity::SolderElectronics ? C(0x2e8b57) : C(0x3a9bd9));
      c.rect(156, 46, 24, 3, YELLOW); c.rect(156, 52, 32, 3, WHITE);
      c.rect(168, 70, 12, 6, C(0x7d8ca4));
      if (act) sparkle(c, 174, 48);
      break;
    case activity::BuildRobot:  // cute friendly robot companion on workbench
      c.rect(154, 42, 32, 24, C(0x9aa4b8)); c.rect(160, 50, 6, 6, YELLOW); c.rect(174, 50, 6, 6, YELLOW);
      c.rect(168, 32, 4, 10, RED); c.rect(150, 68, 40, 26, C(0x7d8ca4));
      if (act) sparkle(c, 170, 28);
      break;
    case activity::ConcertAutograph:
    case activity::RecordShop:
    case activity::WearBandTee:  // vinyl records + stage + autograph star
      c.oval(172, 54, 22, 22, INK); c.oval(172, 54, 8, 8, RED); c.oval(172, 54, 2, 2, WHITE);
      for (int i = 0; i < 3; i++) note(c, 134 + i * 24, 26 + (anim + i) % 6, YELLOW);
      break;
    case activity::MeetPope:
    case activity::MeetDalaiLama:
    case activity::MeetUSPresident:
    case activity::MeetElonMusk:  // VIP red carpet + podium + star
      c.rect(0, 94, W, H - 94, RED);
      c.rect(150, 64, 36, 30, WOOD);
      c.oval(168, 48, 12, 12, k == activity::MeetPope ? WHITE : k == activity::MeetDalaiLama ? C(0xd8483b) : C(0x3a4a8a));
      sparkle(c, 168, 26);
      break;
    case activity::Campfire:
    case activity::Camping:  // tent + glowing campfire
      for (int i = 0; i < 28; i++) c.rect(144 + i / 2, 94 - i, 44 - i, 1, C(0xe06a3b));
      c.oval(122, 92, 8, 6, RED); c.oval(122, 88 - (anim & 1) * 2, 5, 5, YELLOW);
      break;
    case activity::Paragliding:
    case activity::FlyAirplane:
    case activity::FlyRCPlane:  // wing / plane soaring in blue sky
      c.oval(146, 34, 34, 10, RED); c.rect(132, 34, 28, 6, YELLOW);
      c.oval(54, 72, 24, 8, WHITE); c.oval(192, 64, 28, 9, WHITE);
      break;
    default:
      c.oval(168, 56, 18, 18, k == activity::Cinema ? WHITE : YELLOW);
      c.rect(144, 76, 48, 20, WOOD);
      if (act) sparkle(c, 168, 44);
      break;
  }

  if (st.along) companion(c, g, px, py, act);
  creature(c, kin(g), px, py, false, act, act, g.t, 1, Face::Smile, me(g));
  dress(c, kin(g), px, py, stage(g), false, g.form);
  wear_all(c, g, px, py, false);
  c.rect(0, 0, W, 13, NAVY);
  const char *nm = activity::info(k).name;
  for (int i = 0; nm[i] && i < 20; i++) {
    const char ch = nm[i];
    if (ch >= 32 && ch <= 126)
      for (int col = 0; col < 5; col++)
        for (int row = 0; row < 7; row++)
          if (FONT[ch - 32][col] >> row & 1) c.rect(8 + i * 6 + col, 3 + row, 1, 1, WHITE);
  }
  (void)in;
}

void scene(Canvas &c, const Game &g, const Input &in) {
  if (g.scene == Scene::School) school(c, g);
  else if (g.scene == Scene::Fly) flight(c, g, in);
  else if (g.scene == Scene::Shop) shop_draw(c, g, in);
  else if (g.scene == Scene::Wardrobe) wardrobe_draw(c, g);
  else if (g.scene == Scene::Village) village_draw(c, g, in);
  else if (g.scene == Scene::Arcade) arcade_draw(c, g, in);
  else if (g.scene == Scene::Ride) ride_draw(c, g, in);
  else if (g.scene == Scene::FriendHouse) friend_house_draw(c, g);
  else if (g.scene == Scene::Place) place_draw(c, g, in);
  else if (g.scene == Scene::Cave) cave_draw(c, g);
  else if (g.scene == Scene::Activity) activity_draw(c, g, in);
  else space(c, g, in);
}
}  // namespace draw
