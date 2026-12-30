#pragma once
#include <cstdint>

struct Game;
struct Input;

namespace cave {

constexpr int MAX_ROOMS = 9;
constexpr int GW = 15, GH = 8;  // 15x8 tiles of 16x16 px = 240x128 (+ 7px HUD)

enum Tile : uint8_t { Floor = 0, Wall = 1, Block = 2, Key = 3, LockedDoor = 4, Chest = 5 };
enum Dir : uint8_t { North = 0, South = 1, East = 2, West = 3 };

struct Room {  // ~14 bytes per room -> 9 rooms = 126 bytes (fits easily in ESP32 DRAM)
  int8_t gx = 0, gy = 0;
  int8_t next[4] = {-1, -1, -1, -1};  // N, S, E, W neighbor room index
  uint8_t locked = 0;                 // bitmask (1 << Dir)
  uint8_t block_x = 0, block_y = 0;   // 0 = no block
  uint8_t flags = 0;                  // bit 0: has_hopper, bit 1: key_taken, bit 2: chest_taken
  int8_t hopper_y = 2;
};

struct Map {
  uint32_t seed = 0;
  uint8_t rooms = 0;
  int8_t start_room = 0;
  int8_t key_room = 0;
  int8_t chest_room = 0;
  uint16_t wall_col = 0x4228;
  uint16_t floor_col = 0x2146;
  uint16_t accent_col = 0x3DDF;
  Room r[MAX_ROOMS];
};

struct State {
  Map map;
  uint8_t tiles[GH][GW] = {};  // active room's tile map only (120 bytes)
  int8_t room = 0;
  float px = 120.f, py = 64.f;
  float entry_x = 120.f, entry_y = 64.f;
  float hopper_x = 120.f, hopper_y = 40.f, hopper_vx = 34.f, stun_t = 0.f;
  int8_t dir = 1;
  bool has_key = false;
  bool won = false;
  float swing_t = 0.f;
  float t = 0.f;
};

void build_tiles(const Map &m, int idx, uint8_t tiles[GH][GW]);
Map generate_raw(uint32_t seed);      // single attempt from seed
bool solvable(const Map &m);          // verifies start -> key -> chest reachability
Map generate(uint32_t seed);          // always returns a solvable 5..9 room cave (GA6)
uint32_t daily_seed(const Game &g, const Input &in);

void enter(Game &g, uint32_t seed);
void enter_custom(Game &g, uint32_t seed, uint16_t wall, uint16_t floor, uint16_t acc);  // Sprint 20: AI place
bool update(Game &g, const Input &in, float dt, bool a, bool b, bool c);

}  // namespace cave
