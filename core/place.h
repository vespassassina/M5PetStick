#pragma once
#include <cstdint>

struct Game;
struct Input;

namespace place {

enum Id : uint8_t { Paris = 0, Rome = 1, Pisa = 2, COUNT = 3 };

constexpr float PLACE_W = 720.f;  // 3 screens wide (3 * 240)
constexpr float FIND_X[3] = {160.f, 380.f, 580.f};
constexpr float LANDMARK_X = 640.f;

struct State {
  uint8_t id = Paris;
  float x = 40.f;
  float t = 0.f;
  float mini_t = 0.f;
  bool in_game = false;
  float climb_y = 0.f;      // Paris: stairs height 0..100
  float bird_x = 200.f;     // Paris: passing bird / lift x
  uint8_t arch_round = 0;   // Rome: 0..3 arches passed
  uint8_t arch_lit = 1;     // Rome: lit arch 0..2
  uint8_t arch_pick = 1;    // Rome: chosen arch 0..2
  float tower_angle = 0.f;  // Pisa: tilt degrees (-30..30)
  float tower_vel = 0.f;    // Pisa: tilt velocity
  bool won = false;
};

bool found(const Game &g, uint8_t id, int item);
int found_count(const Game &g, uint8_t id);
bool gold(const Game &g, uint8_t id);        // all 3 items found -> gold frame on postcard
uint8_t postcard_id(uint8_t id);             // g.card value for this place
int walk_id_for_card(uint8_t card);          // reverse map for postcard renderer (-1 if not walkable)
const char *name(uint8_t id);

void enter(Game &g, uint8_t id);
bool update(Game &g, const Input &in, float dt, bool a, bool b, bool c);

}  // namespace place
