#pragma once
#include "game.h"
#include <algorithm>
#include <cmath>
#include <cstring>
// Drawing, shared by render.cpp, pet.cpp and scenes.cpp. Colours only through C().
namespace draw {
constexpr uint16_t C(uint32_t h) {
  return ((h >> 8) & 0xF800) | ((h >> 5) & 0x07E0) | ((h >> 3) & 0x001F);
}
struct Canvas {
  uint16_t *fb;
  int zoom = 1, ox = 0, oy = 0;  // bigger around one point
  int x0 = 0, y0 = 0, x1 = W, y1 = H;  // nothing is drawn outside
  int under = 0;  // the menu is above this line: no bubble goes there
  void rect(int x, int y, int w, int h, uint16_t c) {
    if (zoom > 1) { x = ox + (x - ox) * zoom; y = oy + (y - oy) * zoom; w *= zoom; h *= zoom; }
    for (int j = std::max(y0, y); j < std::min(y1, y + h); j++)
      for (int i = std::max(x0, x); i < std::min(x1, x + w); i++) fb[j * W + i] = c;
  }
  void oval(int cx, int cy, int rx, int ry, uint16_t c) {
    for (int y = -ry; y <= ry; y++) {
      int w = std::lround(rx * std::sqrt(1.f - float(y * y) / (ry * ry)));
      rect(cx - w, cy + y, w * 2 + 1, 1, c);
    }
  }
};
constexpr uint16_t INK = C(0x222222), BLUSH = C(0xf5a3a3), WHITE = C(0xffffff), RED = C(0xe8483b), YELLOW = C(0xffd93b), NAVY = C(0x222b52);
constexpr uint16_t WOOD = C(0x8a5a32), DARK = C(0x5a3a22), PALE = C(0xb98a4a), STONE = C(0x8d8d98), SOOT = C(0x2a2320);

// pet.cpp
struct Look { uint16_t body, belly, mark, shell, spot, wool, knit; };
enum class Face { Normal, Smile, Back, Yawn, No, Wow, Strain, Dizzy, Sad, Cross };
Look look(Kin k);
inline int me(const Game &g) { return stage(g) | int(build(g)) << 4; }  // creature's last: age and build
void creature(Canvas &c, Kin k, int x, int y, bool asleep, bool moving, bool mouth, float t, int dir,
              Face face = Face::Normal, int st = Grown);
void dress(Canvas &c, Kin k, int x, int y, int st, bool bed, int form = 0, bool cool = false);  // he wears more as he grows
void shell_icon(Canvas &c, int x, int y);
void wear_item(Canvas &c, int id, int x, int y, int st);
void wear_all(Canvas &c, const Game &g, int x, int y, bool bed);
void mortar(Canvas &c, int x, int y);  // the square cap, y is where it sits
void egg(Canvas &c, Kin k, int x, int y, int r);

// render.cpp
void heart(Canvas &c, int x, int y);
void apple(Canvas &c, int x, int y);
void sparkle(Canvas &c, int x, int y);
void bubble(Canvas &c, int x, int y, int w, int h);
void text(Canvas &c, const char *s, int x, int y, uint16_t col);  // 12 a letter, 16 high
void tool_icon(Canvas &c, Tool t, int x, int y);           // round its middle, as the next two
void thing_icon(Canvas &c, Tool t, int i, int x, int y);
void back_arrow(Canvas &c, int x, int y);
constexpr int GUIDE_W = 24, GUIDE_H = 24, GUIDE_ROWS = 5;  // ten across; app.css says the same
void guide_sheet(Canvas &c);  // for the Hub

// hud.cpp
void air(Canvas &c, const Game &g, const Input &in);  // top left: the weather and the time where he is
void line_mark(Canvas &c, const Input &in);           // top right: the server is there, and Claude

// emote.cpp
void shades(Canvas &c, int x, int y, float t);  // y: his eyes
void says(Canvas &c, const Game &g, int x, int y);

// render.cpp
void digit(Canvas &c, int n, int x, int y, int s, uint16_t col);
void number(Canvas &c, int v, int digits, int x, int y, int s, uint16_t col);
void sky(Canvas &c, const Game &g, const Input &in, int cam, bool n, bool dusk, int sun = 202, int low = 74);

struct Light { bool n, dusk; };
Light light(const Input &in);
void cottage(Canvas &c, int x, int y);
void boat(Canvas &c, int x, int y, int half, int dir, int sailor = 0);  // y is the top of the hull
void note(Canvas &c, int x, int y, uint16_t col);
void fish(Canvas &c, int x, int y, int kind, int dir);
void keepsake(Canvas &c, Keep k, int x, int y);

// outings.cpp
bool outing(Canvas &c, const Game &g);  // the menu or a place; false: neither

// scenes.cpp
void go_icon(Canvas &c, Go what, int x, int y);  // 20x16 round its middle
void schoolhouse(Canvas &c, int x, bool n);
void rocket(Canvas &c, int x, int y, int flame, Kin who, float t, int st, Kin with = NOBODY);  // stands on y, who looks out
void pasts(Canvas &c, const Game &g, int cam);     // those in space, as stars
void scene(Canvas &c, const Game &g, const Input &in);

void envelope(Canvas &c, int x, int y);
void zed(Canvas &c, int x, int y);
void falling(Canvas &c, const Game &g, const Input &in, int px, float z = 1);
void beside_him(Canvas &c, const Game &g, const Input &in, int x, int y);

// world.cpp
void landmark(Canvas &c, int city, int x, int y, int high, bool n, float t);  // stands on y
void souvenir(Canvas &c, int city, int x, int y);
void ground(Canvas &c, int city, bool n);  // what the city stands on
void abroad(Canvas &c, const Game &g, const Input &in);
void holiday(Canvas &c, const Game &g, const Input &in);
void which_way(Canvas &c, const Game &g, bool n);

// family.cpp
void little(Canvas &c, Kin k, int x, int foot, int age, bool asleep, bool moving, int dir, float t);  // a child
void mate(Canvas &c, const Game &g, int x, int y, bool asleep, bool moving, int dir, Face face);
void wedding(Canvas &c, int x, bool n);
void veil(Canvas &c, int x, int y, int side);
void household(Canvas &c, const Game &g, int cam, int px, int py, uint16_t shade);  // all but him
void portrait(Canvas &c, const Game &g, int px, int py);
void rug(Canvas &c, int x, bool n);

// play.cpp
void fun_icon(Canvas &c, Go what, int x, int y);
void flower(Canvas &c, int x, int y, int r, uint16_t col);
void kite(Canvas &c, int x, int y, int r, float t);
void guitar(Canvas &c, int x, int y);
void painting(Canvas &c, int i, int x, int y);     // 17x14 round x, from y
void plane(Canvas &c, int x, int y, float tip, Kin who, float t, bool spin, int st);
void garden(Canvas &c, int x, int y, int good, float grown, bool n, float t);
void hobby(Canvas &c, const Game &g, const Input &in, int px, int py, bool n);
void friend_in(Canvas &c, const Game &g, int x, int side, bool n, uint16_t shade);
void companion(Canvas &c, const Game &g, int x, int y, bool moving, int gap = 34);  // the friend, out with him
void party(Canvas &c, const Game &g, const Input &in, int px, bool n, uint16_t shade);
void flight(Canvas &c, const Game &g, const Input &in);

// moments.cpp
struct Show { int dx = 0, dy = 0, dir = 1; bool moving = false; Face face = Face::Normal; };
Show fight(const Game &g);   // how he stands while a fish pulls
float leaps(float t);
void tackle(Canvas &c, const Game &g, int px, int py, int home, bool n);
void bite_sign(Canvas &c, const Game &g, int px);
void camera(Canvas &c, int x, int y);  // world.cpp
void viewfinder(Canvas &c, float t);
void print(Canvas &c, const Game &g, const Input &in);
void album(Canvas &c, const Game &g, const Input &in);
Show aside(const Game &g);
int aside_zoom(const Game &g);
void aside_props(Canvas &c, const Game &g, int px, int py);
void puff(Canvas &c, float k, int x, int y, int dir, uint16_t col);
void stars_round(Canvas &c, int x, int y, float t);
}  // namespace draw
