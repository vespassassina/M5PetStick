#include "draw.h"
#include <cmath>
// What makes a day: friends at the door, a party, his hobbies, his plane.
namespace draw {
static constexpr uint16_t GAY[5] = {C(0xff6fa8), YELLOW, C(0x55c4e8), C(0x69d84a), C(0xb98af0)};
static void line(Canvas &c, float x0, float y0, float x1, float y1, int s, uint16_t col) {
  const int n = std::max(1, int(std::max(std::fabs(x1 - x0), std::fabs(y1 - y0))));
  for (int i = 0; i <= n; i++) c.rect(std::lround(x0 + (x1 - x0) * i / n), std::lround(y0 + (y1 - y0) * i / n), s, s, col);
}
static void balloon(Canvas &c, int x, int y, uint16_t col) {
  c.oval(x, y, 5, 6, col);
  c.rect(x - 3, y - 3, 2, 3, WHITE);
  c.rect(x - 1, y + 7, 3, 2, col);
}
void flower(Canvas &c, int x, int y, int r, uint16_t col) {
  c.rect(x - r, y - 1, r * 2 + 1, 3, col);
  c.rect(x - 1, y - r, 3, r * 2 + 1, col);
  c.rect(x - 1, y - 1, 3, 3, col == YELLOW ? WOOD : YELLOW);
}

void fun_icon(Canvas &c, Go what, int x, int y) {
  switch (what) {
    case Go::Party:
      line(c, x - 4, y + 4, x, y + 7, 1, WHITE); line(c, x + 4, y + 2, x, y + 7, 1, WHITE);
      balloon(c, x - 5, y - 1, GAY[0]); balloon(c, x + 5, y - 3, GAY[1]);
      break;
    case Go::Paint:  // a palette
      c.oval(x, y, 9, 6, C(0xe3b77a));
      c.oval(x + 4, y + 3, 2, 2, C(0x3b477d));
      c.rect(x - 6, y - 1, 3, 3, RED); c.rect(x - 2, y - 4, 3, 3, YELLOW); c.rect(x + 3, y - 3, 3, 3, C(0x55c4e8)); c.rect(x - 3, y + 2, 3, 3, C(0x4fae4a));
      break;
    case Go::Garden:
      c.rect(x, y, 2, 8, C(0x4fae4a)); c.rect(x + 2, y + 4, 4, 2, C(0x4fae4a)); c.rect(x - 4, y + 2, 4, 2, C(0x4fae4a));
      flower(c, x, y - 3, 4, GAY[0]);
      break;
    case Go::Kite: kite(c, x + 2, y - 2, 5, 0); break;
    case Go::Guitar: guitar(c, x - 3, y + 2); break;
    case Go::Stars:  // a telescope
      line(c, x - 6, y + 2, x + 5, y - 6, 4, C(0x8fb8ff)); c.rect(x + 6, y - 7, 3, 5, WHITE);
      line(c, x - 1, y + 1, x - 5, y + 7, 1, WHITE); line(c, x, y + 1, x + 4, y + 7, 1, WHITE);
      break;
    case Go::Trip:  // a suitcase
      c.rect(x - 3, y - 7, 7, 2, DARK); c.rect(x - 3, y - 7, 1, 4, DARK); c.rect(x + 3, y - 7, 1, 4, DARK);
      c.rect(x - 8, y - 4, 17, 11, C(0xc9793f)); c.rect(x - 5, y - 4, 2, 11, DARK); c.rect(x + 4, y - 4, 2, 11, DARK);
      c.rect(x - 1, y - 1, 3, 3, YELLOW); c.rect(x - 8, y + 6, 17, 1, DARK);
      break;
    case Go::Fly:
      c.oval(x, y, 8, 3, RED); c.rect(x - 9, y - 5, 3, 5, RED);
      c.rect(x - 4, y - 5, 9, 2, WHITE); c.rect(x - 2, y - 3, 1, 4, WHITE); c.rect(x + 2, y - 3, 1, 4, WHITE);
      c.rect(x + 8, y - 4, 1, 9, YELLOW); c.rect(x - 1, y + 4, 3, 3, WHITE);
      break;
    case Go::Date: heart(c, x - 3, y + 1); c.oval(x + 6, y - 5, 2, 2, C(0xff9fc8)); c.oval(x + 9, y - 5, 2, 2, C(0xff9fc8)); for (int i = 0; i < 4; i++) c.rect(x + 4 + i, y - 3 + i, 8 - i * 2, 1, C(0xff9fc8)); break;
    default: break;
  }
}

void kite(Canvas &c, int x, int y, int r, float t) {
  for (int i = 0; i < 4; i++)  // its tail
    c.rect(x - r / 2 - i * (r / 2) + int(1.5f * std::sin(t * 5 + i)), y + r + i * 3, 2, 2, GAY[i]);
  for (int j = -r; j <= r; j++) {
    const int w = (r - std::abs(j)) * 4 / 5;
    c.rect(x - w, y + j, w + 1, 1, j < 0 ? RED : YELLOW);
    c.rect(x + 1, y + j, w, 1, j < 0 ? YELLOW : RED);
  }
}

void guitar(Canvas &c, int x, int y) {  // its belly round x, y; the neck goes up to the right
  line(c, x + 2, y - 3, x + 11, y - 9, 2, DARK);
  c.rect(x + 11, y - 11, 4, 4, WOOD);
  c.oval(x + 1, y - 1, 4, 4, C(0xd98a3a));
  c.oval(x - 3, y + 2, 5, 5, C(0xd98a3a));
  c.oval(x - 1, y, 1, 1, SOOT);
}

void painting(Canvas &c, int i, int x, int y) {  // 17x14 round x, from y
  c.rect(x - 9, y - 1, 19, 16, WOOD);
  const int px = x - 8;
  if (i == 0) {  // the sea at sunset
    c.rect(px, y, 17, 9, C(0xffb06a)); c.oval(x, y + 8, 4, 4, YELLOW); c.rect(px, y + 9, 17, 5, C(0x2a78c0)); c.rect(x - 3, y + 10, 7, 1, YELLOW); c.rect(x - 1, y + 12, 4, 1, YELLOW);
  } else if (i == 1) {  // a flower
    c.rect(px, y, 17, 14, C(0xcfeef8)); c.rect(x, y + 6, 2, 8, C(0x3f8f34)); flower(c, x, y + 5, 4, GAY[0]);
  } else if (i == 2) {  // home
    c.rect(px, y, 17, 14, C(0x8fd3f4)); c.rect(px, y + 10, 17, 4, C(0x69b84a)); c.rect(x - 4, y + 6, 9, 6, WHITE); for (int k = 0; k < 5; k++) c.rect(x - 5 + k, y + 5 - k, 11 - k * 2, 1, RED);
  } else {  // a night
    c.rect(px, y, 17, 14, C(0x27315e)); c.oval(x + 3, y + 5, 3, 3, C(0xf4f1d0)); for (int k = 0; k < 5; k++) c.rect(px + 1 + k * 7 % 15, y + 1 + k * 5 % 9, 1, 1, WHITE); c.rect(px, y + 11, 17, 3, C(0x1a3a4a));
  }
}

void plane(Canvas &c, int x, int y, float tip, Kin who, float t, bool spin, int st) {  // its wheels on y, its nose to the right
  const uint16_t red = C(0xe8483b), dim = C(0xb93228), cream = C(0xfff3d6);
  y -= 12;
  if (who != NOBODY) {
    const Canvas was = c;
    c.y1 = std::min(was.y1, y + 2);
    creature(c, who, x - 2, y - 10, false, false, false, t, 1, Face::Smile, st);
    c.y1 = was.y1;
    c.rect(x - 11, y - 18, 19, 2, DARK);  // goggles, up
    c.rect(x + 0, y - 20, 6, 5, C(0x8fd3f4)); c.rect(x - 8, y - 20, 6, 5, C(0x8fd3f4));
    for (int i = 0; i < 9; i++) c.rect(x - 14 - i * 2, y - 4 + int(1.6f * std::sin(t * 12 + i)), 2, 3, WHITE);  // a scarf
  }
  for (int i = -24; i <= 20; i++) {  // slice by slice, so it can point up or down
    const int h = i < 8 ? 2 + (i + 24) * 6 / 32 : 8 - (i - 8) / 4, m = y - int(std::lround(i * tip));
    if (i < -17) c.rect(x + i, m - 10 + std::max(0, -20 - i), 1, 11, red);
    c.rect(x + i, m - h + 1, 1, h * 2, i > 14 ? cream : red);
    c.rect(x + i, m + h - 2, 1, 2, i > 14 ? C(0xd8c8a0) : dim);
    if (i > -12 && i < 13) c.rect(x + i, m + 3, 1, 3, cream);  // the wing
  }
  const int nose = y - int(std::lround(21 * tip));
  if (spin) c.rect(x + 21, nose - 11 + int(t * 30) % 3 * 3, 2, 17, C(0xe6ebf5));
  else c.rect(x + 21, nose - 9, 2, 18, WOOD);
  c.rect(x + 20, nose - 1, 4, 3, YELLOW);
  for (int s : {-6, 9}) { const int m = y - int(std::lround(s * tip)); c.rect(x + s, m + 6, 2, 4, STONE); c.oval(x + s, m + 10, 2, 2, INK); }
}

void garden(Canvas &c, int x, int y, int good, float grown, bool n, float t) {  // the bed from x, stands on y
  c.rect(x, y - 2, 50, 6, n ? C(0x35261d) : C(0x7a4c2c));
  c.rect(x, y + 1, 50, 1, n ? C(0x281c16) : C(0x5a3a22));
  const uint16_t green = n ? C(0x2a5a3a) : C(0x3f9f3f);
  for (int i = 0; i < 5; i++) {
    const int h = int((5 + good * 5 + i * 3 % 4) * grown), px = x + 5 + i * 10, sway = int(std::lround(std::sin(t * 1.4f + i)));
    c.rect(px, y - 2 - h, 2, h, green);
    if (h > 3) c.rect(px - 3, y - 4 - h / 3, 3, 2, green), c.rect(px + 2, y - 5 - h / 3, 3, 2, green);
    if (good > 0 || i % 2) {
      const uint16_t col = good > 1 && i % 2 == 0 ? YELLOW : GAY[(i * 2 + good) % 5];
      if (grown > .6f) flower(c, px + sway, y - 3 - h, good > 1 && i % 2 == 0 ? 5 : 3, n ? uint16_t((col & 0xF7DE) >> 1) : col);
    }
  }
}

void hobby(Canvas &c, const Game &g, const Input &in, int px, int py, bool n) {  // he is at it
  const float k = 1 - g.hobby_t / HOBBY_TIME;
  const int good = knack(g, g.hobby);
  if (g.hobby == Hobby::Paint) {
    c.oval(px - 1, py - 11, 11, 4, C(0x3f5fc0)); c.rect(px - 2, py - 17, 2, 3, C(0x3f5fc0));  // a beret
    const int ex = px + 36;
    line(c, ex - 5, py - 16, ex - 13, 115, 2, WOOD); line(c, ex + 5, py - 16, ex + 13, 115, 2, WOOD);
    c.rect(ex - 17, py + 4, 34, 3, DARK);
    c.zoom = 2; c.ox = ex; c.oy = py - 24;
    painting(c, std::min(3, g.l.paints % 4), ex, py - 24);
    const int done = int(k * 28);  // what is still white
    c.zoom = 1;
    c.rect(ex - 16, py - 24 + done, 34, 28 - done, WHITE);
    const int bx = ex - 14 + int(13 + 13 * std::sin(g.t * 5)), by = py - 24 + done;
    line(c, px + 12, py + 4, bx, by, 2, PALE);
    c.rect(bx - 1, by - 1, 4, 4, GAY[int(g.t) % 5]);
  } else if (g.hobby == Hobby::Garden) {
    c.oval(px, py - 9, 17, 3, C(0xe3c265)); c.oval(px, py - 12, 9, 5, C(0xe3c265)); c.rect(px - 9, py - 12, 19, 2, RED);  // a straw hat
    garden(c, px + 24, 116, good, .3f + .7f * k, n, g.t);
    const int cx = px + 19, cy = py - 2;
    c.rect(cx - 5, cy, 11, 9, C(0x55a4d8)); line(c, cx + 5, cy + 5, cx + 13, cy, 2, C(0x3f7fb8)); c.rect(cx + 12, cy - 2, 4, 3, C(0x3f7fb8)); c.rect(cx - 8, cy + 1, 3, 6, C(0x3f7fb8));
    for (int i = 0; i < 7; i++) c.rect(cx + 15 + i * 3 + int(g.t * 4 + i) % 2, cy + 1 + int(std::fmod(g.t * 22 + i * 5, 14.f)), 1, 3, C(0xbfeaff));
  } else if (g.hobby == Hobby::Kite) {
    const float rise = std::min(1.f, std::min(k * 5, (1 - k) * 6));
    const int kx = px + 34 + int(rise * 26 + in.tilt * 40 + 9 * std::sin(g.t * 1.3f)), ky = 100 - int(rise * (68 - std::fabs(in.tilt) * 20)) + int(5 * std::sin(g.t * 2.1f));
    for (int i = 0; i <= 40; i++) {  // the string hangs a little
      const float a = i / 40.f;
      c.rect(px + 12 + int((kx - px - 12) * a), py + 4 + int((ky - py - 4) * a + 14 * a * (1 - a)), 1, 1, WHITE);
    }
    kite(c, kx, ky, 10 + good * 2, g.t);
  } else if (g.hobby == Hobby::Guitar) {
    guitar(c, px, py + 6);
    const Song &song = g.song ? *g.song : free_tune(0);
    const float at = song_length(song) + .5f - g.hobby_t;
    float from = 0;
    int hits = 0;
    for (int i = 0; i < song.count && from <= at; from += song.n[i++].ms / 1000.f) {
      if (!song.n[i].hz) continue;
      hits++;
      const float a = (at - from) / 2;  // each note he plays flies off, the high ones further out
      const int from_x = together(g) && song.n[i].hz >= DUET_HZ ? px + int(buddy_x(g) - g.x) - 22 : px;
      if (a < 1) note(c, from_x + 22 + int(10 * std::log2(song.n[i].hz / 400.f) + 4 * std::sin(a * 6 + i)), 92 - int(a * 56), GAY[i % 5]);
    }
    c.rect(px + hits % 2 * 3 - 3, py + 7, 4, 3, look(kin(g)).mark);  // down, up
  } else if (g.hobby == Hobby::Stars) {
    const int tx = px + 24;
    for (int s : {-9, 0, 9}) line(c, tx, py - 2, tx + s, 115, 1, WOOD);
    line(c, tx - 9, py + 2, tx + 14, py - 17, 5, C(0x8fb8ff)); line(c, tx + 14, py - 18, tx + 17, py - 21, 7, WHITE);
    static constexpr int8_t STAR[3][6][2] = {{{0, 0}, {13, 6}, {26, 2}, {38, 10}, {52, 6}, {57, 18}}, {{0, 12}, {12, 0}, {24, 12}, {12, 24}, {0, 12}, {12, 24}}, {{0, 20}, {10, 4}, {22, 14}, {34, 2}, {46, 18}, {60, 8}}};
    const auto &shape = STAR[int(g.l.hobby[int(Hobby::Stars)]) % 3];
    const int sx = px > 110 ? px - 90 : px + 34;
    for (int i = 0; i < 6; i++) {  // he finds the shape
      if (k * 7 < i) break;
      if (i) line(c, sx + shape[i - 1][0], 22 + shape[i - 1][1], sx + shape[i][0], 22 + shape[i][1], 1, C(0x5f78c0));
    }
    for (int i = 0; i < 6; i++) c.rect(sx + shape[i][0] - 1, 21 + shape[i][1], 3, 3, k * 7 < i ? C(0x8fa0d8) : YELLOW);
    const float s = std::fmod(g.t, 5.f);
    if (s < .5f) line(c, 40 + s * 160, 12 + s * 50, 40 + s * 160 - 14, 8 + s * 50, 2, WHITE);  // make a wish
  }
}

void companion(Canvas &c, const Game &g, int x, int y, bool moving, int gap) {
  const int at = x < 64 ? x + gap : x - gap, st = std::max(int(Toddler), stage(g));
  creature(c, g.who, at, y, false, moving, moving, g.t + 1, x < 64 ? -1 : 1, Face::Smile, st);
  dress(c, g.who, at, y, st, false);
}

// the friend's own easel, kite, telescope or rod
static void gear(Canvas &c, const Game &g, int x, int side) {
  if (fishing(g) || g.lost > 0) {
    line(c, x - side * 8, 108, x + side * 24, 60, 2, DARK);
    line(c, x + side * 24, 60, x + side * 86, 107, 1, WHITE);
  } else if (g.hobby_t <= 0) {
    return;
  } else if (g.hobby == Hobby::Paint) {
    const int ex = x + side * 26;
    line(c, ex, 84, ex - 8, 115, 2, WOOD); line(c, ex, 84, ex + 8, 115, 2, WOOD);
    c.rect(ex - 10, 86, 20, 16, WHITE);
    c.rect(ex - 6, 90, 5, 4, RED); c.rect(ex, 93, 6, 5, C(0x3a9bd9)); c.rect(ex - 3, 97, 4, 3, YELLOW);
    line(c, x + side * 8, 106, ex, 94 + int(3 * std::sin(g.t * 4 + 1)), 2, PALE);
  } else if (g.hobby == Hobby::Kite) {
    const int kx = x + side * 30 + int(6 * std::sin(g.t * 1.7f)), ky = 50 + int(5 * std::sin(g.t * 2.4f + 1));
    line(c, x + side * 8, 106, kx, ky, 1, WHITE);
    kite(c, kx, ky, 8, g.t + 2);
  } else if (g.hobby == Hobby::Stars) {
    const int tx = x + side * 18;
    for (int s : {-6, 0, 6}) line(c, tx, 104, tx + s, 115, 1, WOOD);
    line(c, tx - side * 7, 106, tx + side * 10, 91, 4, C(0x8fb8ff));
  }
}

void friend_in(Canvas &c, const Game &g, int x, int side, bool n, uint16_t shade) {  // side: 1 when to his right
  const float gone = std::max({0.f, g.guest - 59, 1 - g.guest});
  const bool date = on_date(g), run = g.play == Play::Chase, joins = together(g) && g.dance > 0;
  const bool busy = g.play != Play::None || g.dance > 0 || g.toy_t > 0 || g.hobby_t > 0 || g.casts > 0 || g.lost > 0;
  const bool chase = !date && !busy && g.guest < 48 && g.guest > 33;
  if (g.by_ship) {
    const int sx = x + side * 32;
    rocket(c, sx, 112 - int(gone * 130), gone > 0 ? 18 : 0, gone > 0 ? g.who : NOBODY, g.t, Elder);
    if (gone > 0) return;
  } else x += side * int(gone * 110);
  if (date) {
    x -= side * 18;
    if (gone == 0 && !g.inside) rug(c, x - side * 14, n);
  }
  if (joins) x += std::lround(6 * std::sin(g.t * 4.5f));  // in step with him
  const bool walks = chase || run || gone > 0;
  const int look_to = run ? g.dir : chase ? (std::sin(g.guest * .9f) > 0 ? 1 : -1) : gone > 0 && g.guest < 1 ? side : -side;
  const int st = g.by_ship ? int(Elder) : std::max(int(Toddler), stage(g)), y = 104 - (joins ? std::abs(int(6 * std::sin(g.t * 9))) : !walks && std::fmod(g.guest, 9.f) < 1.4f ? std::abs(int(5 * std::sin(g.t * 9))) : 0);
  c.oval(x, 115, 12, 2, shade);
  creature(c, g.who, x, y, false, walks, std::fmod(g.guest, 7.f) < 2, g.t + 1, look_to, Face::Smile, st);
  dress(c, g.who, x, y - (walks ? int((g.t + 1) * 8) % 2 : 0), st, false);
  if (gone == 0 && comes_along(g) && std::fabs(g.guest_x - g.x) < 50) gear(c, g, x, side);
  if (date && gone == 0)
    for (int i = 0; i < 2; i++) {
      const float k = std::fmod(g.t * .35f + i * .5f, 1.f);
      heart(c, x - side * 14 + int(6 * std::sin(k * 7 + i * 2)), 82 - int(k * 34));
    }
  if (closeness(g, g.who) >= 3 && g.guest > 30 && !chase && !date) {  // for you
    const int bx = x - side * 16;
    c.rect(bx - 6, 105, 13, 11, n ? C(0xa04a78) : GAY[0]); c.rect(bx - 1, 105, 3, 11, YELLOW); c.rect(bx - 4, 102, 4, 3, YELLOW); c.rect(bx + 1, 102, 4, 3, YELLOW);
  }
}

void party(Canvas &c, const Game &g, const Input &in, int px, bool n, uint16_t shade) {  // behind him
  if (!g.inside && n && in.now.mo == 12 && in.now.d == 31)  // midnight comes
    for (int i = 0; i < 4; i++) {
      const float a = std::fmod(g.t * .7f + i * .27f, 1.f);
      const int fx = 30 + (i * 71 + int(g.t * .7f + i * .27f) * 37) % 180, fy = 26 + i * 13 % 24;
      if (a < .3f) { c.rect(fx, 100 - int(a / .3f * (100 - fy)), 2, 5, YELLOW); continue; }
      const float r = (a - .3f) * 34;
      for (int k = 0; k < 12; k++) c.rect(fx + int(r * std::cos(k * .5236f)), fy + int(r * std::sin(k * .5236f) + (a - .3f) * 12), a < .8f ? 3 : 1, a < .8f ? 3 : 1, GAY[(i + k % 2) % 5]);
    }
  for (int i = 0; i < W; i += 3) c.rect(i, 34 + int(9 * std::sin((i % 80) * .0393f)), 3, 1, DARK);
  for (int i = 0; i < 12; i++) {
    const int x = 10 + i * 20, y = 35 + int(9 * std::sin((x % 80) * .0393f));
    c.oval(x, y + 2, 2, 3, (i + int(g.t * 3)) % 3 ? GAY[i % 5] : WHITE);
  }
  for (int i = 0; i < 6; i++) {  // balloons, tied down
    const int x = px + (i < 3 ? -86 : 62) + i % 3 * 12, sway = int(3 * std::sin(g.t * 1.5f + i)), y = 64 + i % 3 * 7 - (i % 3 == 1) * 14;
    line(c, x + sway, y + 8, px + (i < 3 ? -74 : 74), 112, 1, WHITE);
    balloon(c, x + sway, y, GAY[i % 5]);
  }
  static constexpr int ALONE[GUESTS] = {-32, 58, -58}, WED[GUESTS] = {-62, 58, -88};
  const int *AT = mated(g) ? WED : ALONE, step = party_step(g);
  const Turn turn = party_turn(g);
  if (g.wedding) wedding(c, px - 14, n);
  Kin who[GUESTS];
  const int many = party_guests(g, who);
  for (int i = 0; i < many; i++) {
    const int x = px + AT[i] + step, y = 103 - std::abs(int(7 * std::sin(g.t * 7 + (turn == Turn::Dance ? 0 : i * 1.3f)))), st = std::max(int(Toddler), stage(g));
    const int look = turn == Turn::Dance ? (step > 0 ? 1 : -1) : AT[i] < 0 ? 1 : -1;  // in line, then to the middle
    c.oval(x, 115, 11, 2, shade);
    creature(c, who[i], x, y, false, turn == Turn::Dance, turn == Turn::Song, g.t + (turn == Turn::Dance ? 0 : i), look, Face::Smile, st);
    c.rect(x - 1, y - 21, 3, 3, WHITE);  // a paper hat
    for (int j = 0; j < 8; j++) c.rect(x - j / 2, y - 18 + j, j / 2 * 2 + 1, 1, GAY[(i + j / 3) % 5]);
  }
  // the spots of those who sing and catch: him, the friends, the one he loves
  int at[GUESTS + 2] = {px}, spots = 1;
  for (int i = 0; i < many; i++) at[spots++] = px + AT[i];
  if (mated(g)) at[spots++] = px - 28;
  if (turn == Turn::Song)
    for (int i = 0; i < spots; i++) {
      const float k = std::fmod(g.t * .6f + i * .23f, 1.f);
      note(c, at[i] + 6 + int(4 * std::sin(k * 6 + i)), 74 - int(k * 22), GAY[i % 5]);
    }
  if (turn == Turn::Ball) {  // from one to the next, and back
    std::sort(at, at + spots);
    const float n2 = (7 - g.party) / .7f, k = n2 - int(n2);
    const int round = 2 * (spots - 1), a = int(n2) % round, b = (a + 1) % round;
    auto spot = [&](int j) { return at[j < spots ? j : round - j]; };
    const int bx = spot(a) + int((spot(b) - spot(a)) * k), by = 78 - int(30 * std::sin(k * 3.1416f));
    c.oval(bx, by, 6, 6, WHITE); c.oval(bx, by - 2, 5, 3, GAY[0]); c.rect(bx - 2, by + 2, 5, 2, C(0x55c4e8));
  }
  const int cx = px + 31;  // the cake
  c.rect(cx - 13, 108, 27, 2, WHITE); c.rect(cx - 1, 110, 3, 6, WHITE);
  c.rect(cx - 11, 98, 23, 10, C(0xffc4dc)); c.rect(cx - 11, 98, 23, 3, WHITE); for (int i = 0; i < 4; i++) c.rect(cx - 10 + i * 6, 101, 3, 2, WHITE);
  for (int i : {-6, 0, 6}) { c.rect(cx + i, 92, 2, 6, C(0x55c4e8)); c.rect(cx + i, 89 + int(g.t * 6 + i) % 2, 2, 3, YELLOW); }
}

void flight(Canvas &c, const Game &g, const Input &in) {
  const Light o = light(in);
  constexpr float RUN = 60;  // pixels a second
  const float at = g.scene_t * RUN;
  sky(c, g, in, int(at / 6), o.n, o.dusk);
  c.rect(0, 74, W, H - 74, o.n ? C(0x10305c) : C(0x2a9fd6));
  for (int i = 0; i < 34; i++) c.rect(((i * 71 - int(at * (.5f + (i * 17 % 56) / 56.f))) % 260 + 260) % 260 - 10, 78 + i * 17 % 56, 5 + i % 3 * 3, 1, o.n ? C(0x2b5288) : C(0x7fd0ee));
  auto isle = [&](int x, int y, int rx, int ry) { c.oval(x, y + 3, rx + 8, ry + 2, o.n ? C(0x6e6650) : C(0xf2d791)); c.oval(x, y, rx, ry, o.n ? C(0x2a5238) : C(0x69b84a)); };
  for (int i = 0; i < 3; i++) {  // others, far below
    const int x = 560 + i * 520 - int(at * .8f);
    if (x > -60 && x < W + 60) { isle(x, 96, 26 + i * 6, 5); c.rect(x - 4, 82, 2, 12, WOOD); c.oval(x - 3, 81, 7, 4, o.n ? C(0x2a6a3a) : C(0x3f9f3f)); }
  }
  const float home = g.scene_t < FLIGHT ? 70 - at : 70 + std::max(0.f, (LANDING - (g.scene_t - FLIGHT)) * 70);
  if (home > -330) { isle(int(home), 124, 190, 13); cottage(c, int(home) - 62, 107); }
  for (int i = 0; i < 4; i++) {
    const int x = 330 + i * 430 - int(at * 1.25f), y = 24 + i * 23 % 50;
    if (x > -40 && x < W + 40) { c.oval(x, y, 20, 6, o.n ? C(0x39415e) : WHITE); c.oval(x + 9, y - 5, 11, 7, o.n ? C(0x39415e) : WHITE); }
  }
  auto high = [](float h) { return 113 - int(h * 78); };
  constexpr int X = 66;
  for (int i = 0; i < FLY_STARS; i++) {
    const int x = X + int((star_time(i) - g.scene_t) * RUN);
    if (g.got >> i & 1 || x < -8 || x > W + 8 || g.scene_t >= FLIGHT) continue;
    const int y = high(star_height(i)) - 12, r = 6 + int(g.t * 4 + i) % 2;
    for (int j = -r; j <= r; j++) { const int w = (r - std::abs(j)) / 2; c.rect(x - w, y + j, w * 2 + 1, 1, YELLOW); c.rect(x + j, y - w, 1, w * 2 + 1, YELLOW); }
    c.rect(x - 1, y - 1, 3, 3, WHITE);
  }
  const int y = high(g.height) - (g.height > .02f ? int(1.5f * std::sin(g.t * 3)) : 0);
  if (g.height > .1f) for (int i = 0; i < 7; i++) c.rect(X - 32 - i * 9 - int(at) % 9, y - 11 + int(i * 9 * g.climb * .8f), 4, 2, o.n ? C(0x8f9bc8) : WHITE);
  const bool stands = g.scene_t < .6f || (g.scene_t > FLIGHT && g.height <= 0);
  plane(c, X, y, std::clamp(g.climb * .9f, -.35f, .45f), kin(g), g.t, !stands, stage(g));
  if (g.scene_t < .6f) return;
  c.rect(g.right > 9 ? 187 : 197, 5, g.right > 9 ? 48 : 38, 24, NAVY);  // what he caught
  keepsake(c, Keep::Star, g.right > 9 ? 200 : 210, 22);
  number(c, g.right, g.right > 9 ? 2 : 1, g.right > 9 ? 212 : 222, 9, 3, WHITE);
}
}  // namespace draw
