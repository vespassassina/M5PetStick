#pragma once
#include <cstdint>

struct Game;
struct Input;

namespace arcade {

constexpr int GAMES = 3;      // Catch, Hop, Runner
constexpr float ROUND = 60.f; // one-minute round
constexpr int MAX_OBJS = 6;

enum Kind : uint8_t { Catch, Hop, Runner };

struct Obj { float x, y, v; uint8_t kind; bool on; };

struct State {
  Kind kind = Catch;
  float px = 120, py = 104, vy = 0;  // player position & jump velocity
  float t = 0, spawn = 0, stumble = 0;
  uint16_t score = 0;
  Obj obj[MAX_OBJS] = {};
};

void start(Game &g, Kind k);
void next_game(Game &g);
bool update(Game &g, const Input &in, float dt, bool a, bool b, bool c);  // false when round ends

}  // namespace arcade
