#include "shop.h"
#include "emote.h"
#include "inner.h"
#include <algorithm>
#include <cstring>

namespace shop {
namespace {

const ItemDef CATALOG[ITEMS] = {
    // Sprint 10: 12 wearables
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
    // Sprint 11: 5 home items
    {"Globe", HomeSlot, 60, Home1},
    {"Cactus", HomeSlot, 70, Home2},
    {"Star lights", HomeSlot, 90, Home2},
    {"Aquarium", HomeSlot, 120, ThreeFish},
    {"Record player", HomeSlot, 150, Home3},
    // Sprint 11: 3 garden items
    {"Swing", GardenSlot, 100, TeenUp},
    {"Lanterns", GardenSlot, 150, TeenUp},
    {"Bird house", GardenSlot, 200, TeenUp},
    // Sprint 11: 4 toys
    {"Red kite", ToySlot, 40, ToddlerUp},
    {"Star kite", ToySlot, 50, ToddlerUp},
    {"Gold ball", ToySlot, 60, ToddlerUp},
    {"Mega bubbles", ToySlot, 80, ToddlerUp},
};

constexpr uint8_t PAY_VAL[PayCount] = {1, 1, 2, 2, 3, 2, 5, 2, 1, 5};
constexpr uint8_t PAY_CAP[PayCount] = {10, 5, 6, 6, 15, 20, 15, 20, 5, 5};

int popcount4(uint8_t mask) { return (mask & 1) + ((mask >> 1) & 1) + ((mask >> 2) & 1) + ((mask >> 3) & 1); }

void sync_day(Game &g, const Input &in) {
  const uint16_t d = today(g, in);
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
    case ThreeFish: return popcount4(g.trophies) >= 3;
    case ElderOnly: return stage(g) >= Elder;
    case PupilUp: return stage(g) >= Pupil;
    case ToddlerUp: return stage(g) >= Toddler;
    case TeenUp: return stage(g) >= Teen;
    case Home1: return home_level(g) >= 1;
    case Home2: return home_level(g) >= 2;
    case Home3: return home_level(g) >= 3;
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
  if (owns(g, id) && g.shop.last_bought == uint8_t(id) && g.undo_t > 0) {
    g.shop.owned &= ~(uint64_t(1) << id);
    g.shop.shells = uint16_t(std::min(MAX_SHELLS, int(g.shop.shells) + int(CATALOG[id].price)));
    if (CATALOG[id].slot < Slots && g.shop.worn[CATALOG[id].slot] == uint8_t(id)) g.shop.worn[CATALOG[id].slot] = NONE;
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
  if (CATALOG[id].slot < Slots) g.shop.worn[CATALOG[id].slot] = uint8_t(id);
  g.shop.last_bought = uint8_t(id);
  g.undo_t = 10.f;
  g.touched = true;
  return true;
}

bool wear_toggle(Game &g, int id) {
  if (!owns(g, id) || CATALOG[id].slot >= Slots) return false;
  uint8_t &w = g.shop.worn[CATALOG[id].slot];
  w = (w == uint8_t(id)) ? NONE : uint8_t(id);
  g.touched = true;
  return true;
}

int reaction(const Game &g, int id) {  // 2 = loves, 1 = likes, 0 = puzzled (never unhappy)
  if (id < 0 || id >= ITEMS) return 1;
  const int bold = g.trait[0], live = g.trait[1], cur = g.trait[2];
  const int score = (id % 3 == 0 ? bold : id % 3 == 1 ? live : cur);
  return score >= 25 ? 2 : score >= -25 ? 1 : 0;
}

bool give_gift(Game &g, int id, bool free_gift) {
  if (id < 0 || id >= ITEMS || owns(g, id) || g.gift_box >= 0) return false;
  if (!free_gift) {
    if (!unlocked(g, id) || int(g.shop.shells) < CATALOG[id].price) return false;
    g.shop.shells = uint16_t(int(g.shop.shells) - CATALOG[id].price);
  }
  g.gift_box = int8_t(id);
  g.gift_t = 3.5f;
  g.touched = true;
  inner::say(g, Sound::Gift);
  return true;
}

bool open_gift(Game &g) {
  if (g.gift_box < 0 || g.gift_box >= ITEMS) return false;
  const int id = g.gift_box;
  g.gift_box = -1;
  g.gift_t = 0;
  g.shop.owned |= uint64_t(1) << id;
  if (CATALOG[id].slot < Slots) g.shop.worn[CATALOG[id].slot] = uint8_t(id);
  const int r = reaction(g, id);
  emote(g, r == 2 ? Emote::Love : r == 1 ? Emote::Star : Emote::Question, r == 2 ? "i love it!" : r == 1 ? "thank you!" : "ooh, what's this?");
  g.heart = r == 2 ? 2.5f : 1.5f;
  inner::add(g.love, r == 2 ? -35 : -20);
  inner::add(g.fun, -20);
  if (g.l.sweet != NOBODY && !g.l.wed && g.l.dates < DATES && !(g.shop.once & SweetGift)) {
    g.shop.once |= SweetGift;
    g.l.dates++;
  }
  if (id == 16) g.dance = 4.f;  // record player makes him dance!
  inner::say(g, Sound::Happy);
  g.touched = true;
  return true;
}

bool birthday_gift(Game &g, const Input &in) {
  if (festival(g, in) != Festival::PetBirthday) return false;
  const uint16_t d = today(g, in);
  if (g.shop.last_gift_day == d) return false;
  int items[SHELF];
  const int n = shelf(g, in, items);
  if (n <= 0) return false;
  g.shop.last_gift_day = d;
  return give_gift(g, items[0], true);
}

bool friend_gift(Game &g, const Input &in) {
  const uint16_t d = today(g, in);
  if (g.shop.last_gift_day && d - g.shop.last_gift_day < 7) return false;
  bool close = false;
  for (int i = 0; i < FRIENDS; i++) if (g.l.friends[i] != NOBODY && g.l.close[i] >= FOND) close = true;
  if (!close) return false;
  int items[SHELF];
  const int n = shelf(g, in, items);
  if (n <= 0) return false;
  g.shop.last_gift_day = d;
  return give_gift(g, items[0], true);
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
