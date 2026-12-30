#pragma once
#include <cstdint>

struct Game;
struct Input;

namespace shop {

constexpr int ITEMS = 12;        // Sprint 10: 12 wearable items (room for 64 in owned bitmask)
constexpr int MAX_SHELLS = 9999;
constexpr int SHELF = 6;
constexpr uint8_t NONE = 0xFF;

enum Slot : uint8_t { Head, Face, Neck, Hand, Slots };
enum Pay : uint8_t { Care, Fetch, Hobby, School, Fish, Steps, Trip, ClaudeDone, ClaudeWait, Hello, PayCount };
enum Once : uint8_t { NewAge = 1, Grad = 2, Wed = 4, AllFinds = 8, AllCities = 16 };
enum Lock : uint8_t { Free, AllFish, ElderOnly, PupilUp, ToddlerUp };

struct ItemDef {
  const char *name;
  Slot slot;
  uint16_t price;
  Lock lock;
};

struct State {  // 32 bytes, saved in Save V11
  uint64_t owned = 0;
  uint16_t shells = 0;
  uint16_t day = 0;
  uint8_t daily[PayCount] = {};
  uint8_t worn[Slots] = {NONE, NONE, NONE, NONE};
  uint8_t once = 0;
  uint8_t last_bought = NONE;
  uint8_t spare[4] = {};
};
static_assert(sizeof(State) == 32, "shop::State is 32 bytes");

const ItemDef &item(int id);
bool unlocked(const Game &g, int id);
bool owns(const Game &g, int id);
int earn(Game &g, const Input &in, Pay p, int extra = 0);  // returns shells actually added
int earn_once(Game &g, Once flag, int amount);             // one-time milestone bonus
int shelf(const Game &g, const Input &in, int out[SHELF]); // today's up-to-6 unowned items
bool buy(Game &g, int id);                                 // buy & wear (or refund within 10s if last_bought)
bool wear_toggle(Game &g, int id);                         // wardrobe: put on / take off
void from_before(Game &g);                                 // SH7: retroactive shells (max 200)
void mend(State &s);                                       // sanitize after loading save

}  // namespace shop
