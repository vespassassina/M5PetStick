#include "photo.h"
#include <cstddef>
static constexpr uint32_t MAGIC = 0x314c4f50;  // "POL1"
static uint32_t sum(const Shot &s) {
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < offsetof(Shot, sum); i++) h = (h ^ reinterpret_cast<const uint8_t *>(&s)[i]) * 16777619u;
  return h;
}
void seal(Shot &s) { s.magic = MAGIC; s.sum = sum(s); }
bool good(const Shot &s) {
  return s.magic == MAGIC && s.sum == sum(s) && (s.who == uint8_t(Snap::You) || s.who == uint8_t(Snap::Him));
}
int shot_count(const Shot *all, int n) {
  int c = 0;
  for (int i = 0; i < n; i++) c += good(all[i]);
  return c;
}
int shot_nth(const Shot *all, int n, int k) {
  if (k < 0) return -1;
  for (int i = 0; i < n; i++) {
    if (!good(all[i])) continue;
    int newer = 0;
    for (int j = 0; j < n; j++) newer += good(all[j]) && (all[j].seq > all[i].seq || (all[j].seq == all[i].seq && j < i));
    if (newer == k) return i;
  }
  return -1;
}
int shot_slot(const Shot *all, int n, Snap who) {
  int his = -1, yours = -1;
  for (int i = 0; i < n; i++) {
    if (!good(all[i])) return i;
    int &oldest = all[i].who == uint8_t(Snap::Him) ? his : yours;
    if (oldest < 0 || all[i].seq < all[oldest].seq) oldest = i;
  }
  return his >= 0 ? his : who == Snap::You ? yours : -1;
}
uint32_t shot_next(const Shot *all, int n) {
  uint32_t top = 0;
  for (int i = 0; i < n; i++) if (good(all[i]) && all[i].seq > top) top = all[i].seq;
  return top + 1;
}
Game pose(const Game &g) {
  Game p = g;
  p.tools = p.snap = p.print_t = p.fade = 0;
  p.hold_b = -1;
  p.card = false;
  p.cheese = true;
  if (p.aside == Aside::Camera) { p.aside = Aside::Selfie; p.aside_t = 1.5f; p.zoom = 0; }
  return p;
}
void thumb(const uint16_t *fb, uint16_t *out) {
  for (int y = 0; y < THUMB_H; y++)
    for (int x = 0; x < THUMB_W; x++) out[y * THUMB_W + x] = fb[(y * 3 + 1) * W + x * 3 + 1];
}
