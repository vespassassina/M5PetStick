#pragma once
#include <cstdint>
#include "clock.h"
constexpr int W = 240, H = 135, WORLD = 720, MAX_APPLES = 4;
enum class Screen : uint8_t { Eggs, Hatch, Island, Clock, Setup };
enum class Tool : uint8_t { Apple, Hand, Ball };
enum class Want : uint8_t { None, Food, Rest, Play, Love };
enum class Sky : uint8_t { Clear, Clouds, Overcast, Fog, Rain, Snow, Storm };
enum class Link : uint8_t { None, Busy, Ok, Bad };  // to your Wi-Fi
enum class Sound : uint8_t { None, Egg, Eat, Happy, No };
struct Input {
  bool a = false, b = false;  // held
  bool shake = false;
  float tilt = 0;             // -1..1, positive = right side down
  int hour = 12;              // local
  Clock now;                  // local
  int battery = 100;          // percent
  int rise = 7 * 60, set = 19 * 60;  // sun, local minutes
  Sky sky = Sky::Clear;
  const uint8_t *qr = nullptr;  // on Screen::Setup: what to scan,
  int code = 0;                 // the password of the stick's own Wi-Fi, 8 digits,
  Link link = Link::None;       // and how it went
};
struct Apple { float x, y; bool on; };
struct Ball { float x, y, vx, vy, home; bool on, held; };
struct Game {
  Screen screen = Screen::Eggs;
  int species = 0;            // 0 Pip, 1 Ember, 2 Bubble
  float hunger = 65, energy = 10, fun = 40, love = 30;  // wants: 0 content .. 100 badly
  float x = WORLD / 2, goal = WORLD / 2;
  int dir = 1;
  bool front = false;         // faces you
  bool asleep = false, moving = false, nap = false;
  float t = 0, hatch = 0, wait = 0, hold = 0;
  float eat = 0, heart = 0, refuse = 0, smile = 0, greet = 0, sulk = 0, hug = 0, tools = 0;  // seconds left
  float grass = 0;            // 0 short .. 1 long, after a long absence
  Tool tool = Tool::Apple;
  bool wasA = false, wasB = false;
  uint32_t rng = 12345;
  Apple apples[MAX_APPLES] = {};
  Ball ball = {};
  Clock clock;                // being set, on Screen::Clock
  int field = 0;              // hour, minute, day, month, year
  // For the device to read and clear
  bool touched = false;       // something worth saving happened
  bool clock_set = false;
  Sound sound = Sound::None;
};
void update(Game &g, const Input &in, float dt);
void elapse(Game &g, float seconds, int hour);   // time passed unwatched; hour = now. Stops after 48 h
void welcome(Game &g, float away, int hour);     // you are back after this many seconds
Want want(const Game &g);
bool yawning(const Game &g, const Input &in);
bool pet_night(int hour);                        // its bedtime
int apple_count(const Game &g);
void render(const Game &g, const Input &in, uint16_t *fb);  // RGB565, W*H
