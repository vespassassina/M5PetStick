#pragma once
#include <cstdint>
#include "life.h"

struct Game;
struct Input;

namespace street {

constexpr int MATES = 3;
constexpr float STREET_W = 600.f;
constexpr float VILLAGE_EXIT = 30.f;   // left edge back to island (or right edge back home)
constexpr float CAFE = 115.f;
constexpr float BAKERY = 225.f;
constexpr float FRUIT = 335.f;
constexpr float SQUARE = 455.f;
constexpr float DOOR_SHOP = 545.f;

enum Spot : uint8_t { Nowhere, AtCafe, AtBakery, AtFruit, AtSquare, AtShop };
enum Folk : uint8_t { Nobody, Baker, Fisher, Musician };

struct Mate {
  Kin kin;
  uint8_t loves;       // 0..5 food/hobby index they love
  const char *name;
};

Mate classmate(const Game &g, int i);        // i = 0..2; deterministic from pet id (GA1)
Folk folk_now(const Input &in);              // people keep hours: bread morning, music dusk, nobody in storm
bool open_now(const Input &in, Spot s);      // stalls/cafe open based on hour & storm
Spot spot_at(float x);                       // which place is near x
void enter(Game &g);                         // start a village visit
bool update(Game &g, const Input &in, float dt, bool a, bool b, bool c);  // false when visit ends
bool interact(Game &g, const Input &in);     // interact with current spot (A button or autonomous)

}  // namespace street
