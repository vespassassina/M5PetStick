#include "feast.h"

#include <algorithm>

namespace {
bool had(const Game &g, const Clock &now, Feast which) { return g.gift_year == now.y % 100 && (g.gifts >> int(which) & 1); }
Feast morning_after(const Input &in) {
  const int md = in.now.mo * 100 + in.now.d;
  if (!in.dated || pet_night(in.hour) || (md != 1206 && md != 1225 && md != 106)) return Feast::None;
  return feasting(in.now, true).which;
}
}  // namespace

Feast visitor(const Game &g, const Input &in) {
  const Feasting f = feasting(in.now, in.dated);
  if (!f.eve || f.which == Feast::NewYear || in.hour < 18 || pet_night(in.hour) || had(g, in.now, f.which)) return Feast::None;
  return f.which;
}
Feast owed(const Game &g, const Input &in) {
  const Feast f = morning_after(in);
  return f == Feast::None || had(g, in.now, f) ? Feast::None : f;
}
Feast left_by(const Game &g, const Input &in) {
  const Feast f = morning_after(in);
  return f != Feast::None && had(g, in.now, f) ? f : Feast::None;
}
void give(Game &g, const Clock &now, Feast which) {
  if (g.gift_year != now.y % 100) { g.gift_year = uint8_t(now.y % 100); g.gifts = 0; }
  g.gifts |= uint16_t(1u << int(which));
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
  if (md >= 1129 && md <= 1206) {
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
