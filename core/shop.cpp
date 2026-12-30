#include "shop.h"
#include "inner.h"
#include <algorithm>
#include <cstring>

namespace shop {
namespace {

const ItemDef CATALOG[ITEMS] = {
    {"Beanie", Head, 20, Free},
    {"Cap", Head, 25, Free},
    {"Straw hat", Head, 30, Free},
    {"Flower", Head, 20, Free},
    {"Bow", Head, 25, Free},
    {"Party hat", Head, 40, Free},
    {"Top hat", Head, 80, AllFish},
    {"Crown", Head, 200, ElderOnly},
    {"Round glasses", Face, 30, PupilUp},
    {"Sunglasses", Face, 40, PupilUp},
    {"Red scarf", Neck, 25, ToddlerUp},
    {"Bow tie", Neck, 35, ToddlerUp},
};

constexpr uint8_t PAY_VAL[PayCount] = {1, 1, 2, 2, 3, 2, 5, 2, 1, 5};
constexpr uint8_t PAY_CAP[PayCount] = {10, 5, 6, 6, 15, 20, 15, 20, 5, 5};

void sync_day(Game &g, const Input &in) {
  const uint16_t d = today(g, in);
  // SH2: only reset when the day moves strictly forward, so setting the clock back never pays twice.
  if (d > g.shop.day) {
    g.shop.day = d;
    memset(g.shop.daily, 0, sizeof g.shop.daily);
  }
}

int add_shells(Game &g, int amount) {
  if (amount <= 0) return 0;
  const int before = g.shop.shells;
  g.shop.shells = uint16_t(std::min(MAX_SHELLS, before + amount));
  const int got = int(g.shop.shells) - before;
  if (got > 0) {
    g.shell_pop = 2.f;
    g.shell_gain = uint8_t(std::min(255, got));
    g.touched = true;
  }
  return got;
}

}  // namespace

const ItemDef &item(int id) { return CATALOG[id >= 0 && id < ITEMS ? id : 0]; }

bool unlocked(const Game &g, int id) {
  if (id < 0 || id >= ITEMS) return false;
  switch (CATALOG[id].lock) {
    case Free: return true;
    case AllFish: return (g.trophies & 15) == 15;
    case ElderOnly: return stage(g) >= Elder;
    case PupilUp: return stage(g) >= Pupil;
    case ToddlerUp: return stage(g) >= Toddler;
  }
  return false;
}

bool owns(const Game &g, int id) { return id >= 0 && id < ITEMS && ((g.shop.owned >> id) & 1u) != 0; }

int earn(Game &g, const Input &in, Pay p, int extra) {
  if (int(p) >= PayCount) return 0;
  sync_day(g, in);
  uint8_t &used = g.shop.daily[int(p)];
  const int room = std::max(0, int(PAY_CAP[int(p)]) - int(used));
  const int base = std::min(int(PAY_VAL[int(p)]), room);
  used = uint8_t(used + base);
  return add_shells(g, base + std::max(0, extra));
}

int earn_once(Game &g, Once flag, int amount) {
  if (g.shop.once & uint8_t(flag)) return 0;
  g.shop.once |= uint8_t(flag);
  return add_shells(g, amount);
}

int shelf(const Game &g, const Input &in, int out[SHELF]) {
  int pool[ITEMS], pn = 0;
  for (int i = 0; i < ITEMS; i++) if (!owns(g, i)) pool[pn++] = i;
  if (pn <= SHELF) {
    for (int i = 0; i < pn; i++) out[i] = pool[i];
    return pn;
  }
  const uint16_t d = today(g, in);
  const int offset = (d * 3) % pn;
  for (int i = 0; i < SHELF; i++) out[i] = pool[(offset + i) % pn];
  return SHELF;
}

bool buy(Game &g, int id) {
  if (id < 0 || id >= ITEMS) return false;
  // 10-second undo on the last bought item
  if (owns(g, id) && g.shop.last_bought == uint8_t(id) && g.undo_t > 0) {
    g.shop.owned &= ~(uint64_t(1) << id);
    g.shop.shells = uint16_t(std::min(MAX_SHELLS, int(g.shop.shells) + int(CATALOG[id].price)));
    if (g.shop.worn[CATALOG[id].slot] == uint8_t(id)) g.shop.worn[CATALOG[id].slot] = NONE;
    g.shop.last_bought = NONE;
    g.undo_t = 0;
    g.touched = true;
    return true;
  }
  if (owns(g, id) || !unlocked(g, id)) return false;
  const int price = CATALOG[id].price;
  if (int(g.shop.shells) < price) return false;
  g.shop.shells = uint16_t(int(g.shop.shells) - price);
  g.shop.owned |= uint64_t(1) << id;
  g.shop.worn[CATALOG[id].slot] = uint8_t(id);
  g.shop.last_bought = uint8_t(id);
  g.undo_t = 10.f;
  g.touched = true;
  return true;
}

bool wear_toggle(Game &g, int id) {
  if (!owns(g, id)) return false;
  uint8_t &w = g.shop.worn[CATALOG[id].slot];
  w = (w == uint8_t(id)) ? NONE : uint8_t(id);
  g.touched = true;
  return true;
}

void from_before(Game &g) {
  const int earned = int(g.fed) + int(g.fetched) + int(g.petted) + int(g.trips) * 5 + int(g.caught) * 3;
  g.shop.shells = uint16_t(std::min(200, std::max(0, earned)));
}

void mend(State &s) {
  s.shells = uint16_t(std::min<int>(MAX_SHELLS, s.shells));
  s.owned &= (uint64_t(1) << ITEMS) - 1u;
  for (int i = 0; i < PayCount; i++) s.daily[i] = std::min(s.daily[i], PAY_CAP[i]);
  for (int i = 0; i < Slots; i++) {
    if (s.worn[i] != NONE && (s.worn[i] >= ITEMS || !((s.owned >> s.worn[i]) & 1u) || CATALOG[s.worn[i]].slot != Slot(i)))
      s.worn[i] = NONE;
  }
  if (s.last_bought != NONE && s.last_bought >= ITEMS) s.last_bought = NONE;
}

}  // namespace shop
