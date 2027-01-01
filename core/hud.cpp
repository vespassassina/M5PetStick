#include "draw.h"
#include <cstdio>
#include <cstring>
namespace draw {
namespace {
void cloud(Canvas &c, int x, int y, uint16_t col) { c.oval(x + 4, y + 7, 4, 3, col); c.oval(x + 8, y + 5, 4, 4, col); c.oval(x + 11, y + 7, 3, 3, col); c.rect(x + 3, y + 8, 10, 3, col); }
void icon(Canvas &c, Sky s, bool night, int x, int y) {  // 16x16 from its corner
  constexpr uint16_t GREY = C(0xc9cfdc), DULL = C(0x8b93a6), BLUE = C(0x6fc3ff);
  if (s == Sky::Clear || s == Sky::Clouds) {
    const int cx = x + (s == Sky::Clear ? 7 : 10), cy = y + (s == Sky::Clear ? 8 : 5), r = s == Sky::Clear ? 5 : 4;
    c.oval(cx, cy, r, r, night ? WHITE : YELLOW);
    if (night) c.oval(cx + 3, cy - 2, r - 1, r - 1, NAVY);
    else if (s == Sky::Clear) for (int i : {-1, 1}) { c.rect(cx + i * 7, cy, 2, 1, YELLOW); c.rect(cx, cy + i * 7, 1, 2, YELLOW); }
    if (s == Sky::Clouds) cloud(c, x, y + 4, GREY);
    return;
  }
  if (s == Sky::Fog) { for (int i = 0; i < 4; i++) c.rect(x + (i % 2 ? 2 : 0), y + 3 + i * 3, 13, 2, i % 2 ? GREY : DULL); return; }
  cloud(c, x, y, s == Sky::Storm ? DULL : GREY);
  if (s == Sky::Rain) for (int i = 0; i < 3; i++) c.rect(x + 3 + i * 4, y + 12, 2, 4, BLUE);
  if (s == Sky::Snow) for (int i = 0; i < 3; i++) c.rect(x + 3 + i * 4, y + 12 + (i % 2) * 2, 2, 2, WHITE);
  if (s == Sky::Storm) { c.rect(x + 8, y + 11, 3, 3, YELLOW); c.rect(x + 6, y + 13, 3, 3, YELLOW); }
}
void lit(Canvas &c, const char *s, int x, int y) { text(c, s, x + 1, y + 1, INK); text(c, s, x, y, WHITE); }  // readable on any sky
}  // namespace

void air(Canvas &c, const Game &, const Input &in) {
  const Outside &o = in.out;
  const int left = in.battery < 15 ? 28 : 3;  // past the low battery
  int y = 3;
  char s[8];
  if (o.weather) {
    const int m = o.minute >= 0 ? o.minute : in.hour * 60 + in.now.mi;
    c.rect(left - 1, y - 1, 18, 18, NAVY);
    icon(c, o.sky, m < in.rise || m >= in.set, left, y);
    int x = left + 21;
    if (o.temp > -100 && o.temp < 100) {
      snprintf(s, sizeof s, "%d", o.temp);
      lit(c, s, x, y);
      x += int(strlen(s)) * 12;
      c.oval(x + 2, y + 2, 3, 3, INK); c.oval(x + 1, y + 1, 3, 3, WHITE); c.oval(x + 1, y + 1, 1, 1, NAVY);  // degrees
      x += 12;
    }
    if (o.hum >= 0 && o.hum <= 100) { snprintf(s, sizeof s, "%d%%", o.hum); lit(c, s, x, y); }
    y += 19;
  }
  if (o.minute >= 0) {
    snprintf(s, sizeof s, "%02d:%02d", o.minute / 60 % 24, o.minute % 60);
    lit(c, s, left, y);
  }
}

void line_mark(Canvas &c, const Input &in) {
  if (in.claude != Claude::Off) {  // Claude's spark
    constexpr uint16_t HOT = C(0xff9a62);
    const int x = W - (in.linked ? 27 : 10), y = 8;
    c.rect(x - 8, 2, 15, 13, NAVY);
    c.rect(x - 6, y, 11, 1, HOT);
    c.rect(x - 1, y - 5, 1, 11, HOT);
    for (int i = 2; i <= 3; i++) for (int dx : {-i, i}) for (int dy : {-i, i}) c.rect(x - 1 + dx, y + dy, 1, 1, HOT);
    c.rect(x - 2, y - 1, 3, 3, HOT);
    c.rect(x - 1, y, 1, 1, WHITE);
  }
  if (!in.linked) return;  // the server: three arcs, as of a signal
  c.rect(W - 17, 2, 15, 13, NAVY);
  constexpr uint16_t ON = C(0x7ee0a0);
  c.rect(W - 11, 11, 3, 3, ON);
  c.rect(W - 13, 8, 7, 2, ON); c.rect(W - 14, 9, 2, 1, ON); c.rect(W - 7, 9, 2, 1, ON);
  c.rect(W - 14, 4, 9, 2, ON); c.rect(W - 16, 6, 3, 1, ON); c.rect(W - 6, 6, 3, 1, ON);
}
}  // namespace draw
