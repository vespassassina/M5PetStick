#pragma once
#include <cstdint>

struct Game;
struct Input;

namespace activity {

enum Tier : uint8_t { Mundane = 0, Common = 1, Fun = 2, Uncommon = 3 };

enum Kind : uint8_t {
  // Mundane / daily (0..5)
  GroceryShop = 0,
  BusRide,
  Library,
  Laundry,
  PostOffice,
  CoffeeBreak,
  // Common / out & about (6..11)
  Sightseeing,
  Museum,
  Church,
  ParkWalk,
  Cinema,
  FarmersMarket,
  // Fun / social (12..17)
  PoolParty,
  Snowboarding,
  TargetRange,
  Casino,
  Bowling,
  Karaoke,
  // Uncommon / special (18..23)
  HotAirBalloon,
  Aquarium,
  BotanicalGarden,
  JazzClub,
  Planetarium,
  FleaMarket,
  COUNT
};

struct Info {
  const char *name;       // short display title (<= 16 chars)
  const char *note;       // short away/diary note (<= 16 chars)
  Tier tier;
  int8_t fun_delta;       // negative reduces boredom (good)
  int8_t energy_delta;    // positive drains a bit of energy
  uint8_t shells;         // optional bonus shells (0..3)
};

struct State {
  uint8_t kind = GroceryShop;
  float t = 0.f;
  float action_t = 0.f;   // animation pulse when pressing A (shoot, splash, spin, bowl, sing)
  uint8_t hits = 0;       // score/counter inside the activity
};

const Info &info(uint8_t kind);
uint8_t pick(uint32_t &rng, int hour);  // weighted pick across mundane/common/fun/uncommon
void enter(Game &g, uint8_t kind);
bool update(Game &g, const Input &in, float dt, bool a, bool b, bool c);

}  // namespace activity
