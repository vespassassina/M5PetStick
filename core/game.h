#pragma once
#include <cstdint>
constexpr int W = 240, H = 135, WORLD = 720, MAX_APPLES = 4;
enum class Screen : uint8_t { Eggs, Hatch, Island };
struct Input {
  bool a = false, b = false;  // held
  bool shake = false;
  float tilt = 0;             // -1..1, positive = right side down
  int hour = 12;
};
struct Apple { float x, y; bool on; };
struct Game {
  Screen screen = Screen::Eggs;
  int species = 0;            // 0 Pip, 1 Ember, 2 Bubble
  float hunger = 20;          // 0 full .. 100 starving
  float x = WORLD / 2, goal = WORLD / 2;
  int dir = 1;
  bool asleep = false, moving = false;
  float t = 0, hatch = 0, eat = 0, heart = 0, wait = 0, hold = 0;
  bool wasA = false, wasB = false;
  uint32_t rng = 12345;
  Apple apples[MAX_APPLES] = {};
};
void update(Game &g, const Input &in, float dt);
void elapse(Game &g, float seconds);  // time passed while off
int apple_count(const Game &g);
void render(const Game &g, const Input &in, uint16_t *fb);  // RGB565, W*H
