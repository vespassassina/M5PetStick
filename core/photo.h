#pragma once
#include "game.h"
// Polaroids. Each has a slot in flash: this header, then the picture as it was on the screen.
struct Shot {
  uint32_t magic, seq;            // seq: the higher, the newer
  uint16_t year;                  // 0: the clock was never set
  uint8_t month, day, hour, minute, who, kin;  // who: Snap
  uint32_t sum;
};
static_assert(sizeof(Shot) == 20, "lies in flash");
constexpr int SHOTS = 48, SHOT_SLOT = 0x10000, SHOT_PIXELS = 256, SHOT_BYTES = W * H * 2;
constexpr int THUMB_W = W / 3, THUMB_H = H / 3;
constexpr float PRINT = 3.5f;  // seconds it comes out for
void seal(Shot &s);
bool good(const Shot &s);
int shot_count(const Shot *all, int n);
int shot_nth(const Shot *all, int n, int k);      // the slot of the k-th newest, or -1
int shot_slot(const Shot *all, int n, Snap who);  // where the next one goes: he never writes over yours. -1: no room
uint32_t shot_next(const Shot *all, int n);
Game pose(const Game &g);                         // the moment without menus, and he smiles
void thumb(const uint16_t *fb, uint16_t *out);
