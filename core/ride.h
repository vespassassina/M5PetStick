#pragma once
#include <cstdint>

struct Game;
struct Input;

namespace ride {

constexpr int WHEELS = 5;      // Skateboard, Bicycle, Electric scooter, Motorbike, Jeep
constexpr float DURATION = 60.f;

enum Wheel : uint8_t { Skateboard, Bicycle, Scooter, Motorbike, Jeep };

struct State {
  Wheel wheel = Skateboard;
  float t = 0, dist = 0, speed = 45.f;
  float y = 104.f, vy = 0, trick = 0, bell = 0;
  bool headlight = false;
};

bool unlocked(const Game &g, Wheel w);
void start(Game &g, Wheel w);
void next_wheel(Game &g);
bool update(Game &g, const Input &in, float dt, bool a, bool b, bool c);  // false when ride ends

}  // namespace ride
