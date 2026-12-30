#pragma once
#include <cstdint>

struct Game;
struct Input;

namespace shop {

constexpr int ITEMS = 24;        // Sprint 10 (12 wearables) + Sprint 11 (5 home, 3 garden, 4 toys)
constexpr int MAX_SHELLS = 9999;
constexpr int SHELF = 6;
constexpr uint8_t NONE = 0xFF;

enum Slot : uint8_t { Head, Face, Neck, Hand, Slots, HomeSlot = 4, GardenSlot = 5, ToySlot = 6 };
enum Pay : uint8_t { Care, Fetch, Hobby, School, Fish, Steps, Trip, ClaudeDone, ClaudeWait, Hello, PayCount };
enum Once : uint8_t { NewAge = 1, Grad = 2, Wed = 4, AllFinds = 8, AllCities = 16, SweetGift = 32 };
enum Lock : uint8_t { Free, AllFish, ElderOnly, PupilUp, ToddlerUp, TeenUp, Home1, Home2, Home3, ThreeFish };

struct ItemDef {
  const char *name;
  Slot slot;
  uint16_t price;
  Lock lock;
};

struct State {  // 32 bytes, saved in Save V11 (unchanged layout!)
  uint64_t owned = 0;
  uint16_t shells = 0;
  uint16_t day = 0;
  uint8_t daily[PayCount] = {};
  uint8_t worn[Slots] = {NONE, NONE, NONE, NONE};
  uint8_t once = 0;
  uint8_t last_bought = NONE;
  uint16_t last_gift_day = 0;   // Sprint 12: friend/birthday gift cooldown
  uint8_t spare[2] = {};
};
static_assert(sizeof(State) == 32, "shop::State is 32 bytes");

const ItemDef &item(int id);
bool unlocked(const Game &g, int id);
bool owns(const Game &g, int id);
int earn(Game &g, const Input &in, Pay p, int extra = 0);  // returns shells actually added
int earn_once(Game &g, Once flag, int amount);             // one-time milestone bonus
int shelf(const Game &g, const Input &in, int out[SHELF]); // today's up-to-6 unowned items
bool buy(Game &g, int id);                                 // buy & wear/place (or refund within 10s if last_bought)
bool wear_toggle(Game &g, int id);                         // wardrobe: put on / take off
// Sprint 12: gifts
int reaction(const Game &g, int id);                       // 2 = loves, 1 = likes, 0 = puzzled (never unhappy)
bool give_gift(Game &g, int id, bool free_gift = false);   // wraps item in a gift box in front of him
bool open_gift(Game &g);                                   // opens the box: owns, wears/places, reacts
bool birthday_gift(Game &g, const Input &in);              // free gift on pet birthday (every 30 days)
bool friend_gift(Game &g, const Input &in);                // close friend brings a gift (max once/week)
void from_before(Game &g);                                 // SH7: retroactive shells (max 200)
void mend(State &s);                                       // sanitize after loading save

}  // namespace shop
