#include "feast.h"
#include <cmath>

#include <algorithm>

namespace {
bool had(const Game &g, const Clock &now, Feast which) { return g.gift_year == now.y % 100 && (g.gifts >> int(which) & 1); }
void set_bit(Game &g, const Clock &now, int bit) {
  if (g.gift_year != now.y % 100) { g.gift_year = now.y % 100; g.gifts = 0; }
  g.gifts |= uint16_t(1 << bit);
}
constexpr int EGG_BIT = 8;  // bits 8..12 of the presents are the eggs found
// Days since Easter Sunday (the anonymous Gregorian computus).
int since_easter(const Clock &now) {
  const int y = now.y, a = y % 19, b = y / 100, c = y % 100, h = (19 * a + b - b / 4 - (b - (b + 8) / 25 + 1) / 3 + 15) % 30;
  const int l = (32 + 2 * (b % 4) + 2 * (c / 4) - h - c % 4) % 7, m = (a + 11 * h + 22 * l) / 451, n = h + l - 7 * m + 114;
  return int((seconds({y, now.mo, now.d, 0, 0}) - seconds({y, n / 31, n % 31 + 1, 0, 0})) / 86400);
}
// The visitor nobody greeted: the morning after, or for the bunny from noon of the same day.
Feast after_visit(const Input &in) {
  const int md = in.now.mo * 100 + in.now.d;
  if (!in.dated || pet_night(in.hour)) return Feast::None;
  if (since_easter(in.now) == 0) return in.hour >= 12 ? Feast::Easter : Feast::None;
  if (md == 1101) return Feast::Halloween;
  if (md != 1206 && md != 1225 && md != 106) return Feast::None;
  return feasting(in.now, true).which;
}
}

Feast visitor(const Game &g, const Input &in) {
  const Feasting f = feasting(in.now, in.dated);
  if (pet_night(in.hour) || f.which == Feast::NewYear || had(g, in.now, f.which)) return Feast::None;
  const bool here = f.which == Feast::Easter ? f.today && in.hour < 12 : f.eve && in.hour >= 18;
  return here ? f.which : Feast::None;
}
Feast owed(const Game &g, const Input &in) {
  const Feast f = after_visit(in);
  return f == Feast::None || had(g, in.now, f) ? Feast::None : f;
}
Feast left_by(const Game &g, const Input &in) {
  const Feast f = after_visit(in);
  return f != Feast::None && had(g, in.now, f) ? f : Feast::None;
}
void give(Game &g, const Clock &now, Feast which) {
  set_bit(g, now, int(which));
  g.presented = true;
  g.shop.shells = uint16_t(std::min(9999, int(g.shop.shells) + 15));
  g.hunger = std::max(0.f, g.hunger - 25);  // the sweets
  g.fun = std::max(0.f, g.fun - 25);
}

Feasting feasting(const Clock &now, bool dated) {
  Feasting f;
  if (!dated) return f;
  const int d = now.d, md = now.mo * 100 + d;
  int day = 0;  // of getting ready, counted from 1
  const int easter = since_easter(now);
  if (easter >= -7 && easter <= 0) {
    f = {Feast::Easter, 0, false, easter == 0};
    day = easter + 8;
  } else if (md >= 1024 && md <= 1031) {
    f = {Feast::Halloween, 0, md == 1031, md == 1031};
    day = d - 23;
  } else if (md >= 1129 && md <= 1206) {
    f = {Feast::Nicholas, 0, md == 1205, md == 1206};
    day = now.mo == 11 ? d - 28 : d + 2;
  } else if (md >= 1207 && md <= 1225) {
    f = {Feast::Christmas, 0, md == 1224, md >= 1224};
    day = d - 6;
  } else if (md >= 1227 || md <= 101) {
    f = {Feast::NewYear, 0, md == 1231, md == 1231 || md == 101};
    day = now.mo == 12 ? d - 26 : d + 5;
  } else if (md >= 102 && md <= 106) {
    f = {Feast::Befana, 0, md == 105, md == 106};
    day = d - 1;
  }
  f.up = std::min(day, 7);
  return f;
}

float egg_at(int k) {
  static constexpr float X[EGGS] = {90, 190, 320, 430, 560};
  return X[k];
}
bool egg_hunt_on(const Input &in) { return in.dated && !pet_night(in.hour) && since_easter(in.now) == 0; }
bool egg_found(const Game &g, const Clock &now, int k) { return g.gift_year == now.y % 100 && (g.gifts >> (EGG_BIT + k) & 1); }
int find_egg(Game &g, const Clock &now, float x) {
  for (int k = 0; k < EGGS; k++) {
    if (std::fabs(x - egg_at(k)) > 8 || egg_found(g, now, k)) continue;
    set_bit(g, now, EGG_BIT + k);
    int n = 0;
    for (int j = 0; j < EGGS; j++) n += egg_found(g, now, j);
    if (n == EGGS) g.shop.shells = uint16_t(std::min(9999, int(g.shop.shells) + 10));
    return n;
  }
  return 0;
}
