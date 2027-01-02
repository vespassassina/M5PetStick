#pragma once
#include "game.h"

namespace draw { struct Canvas; }

// The feasts he gets ready for (docs/specs/festivals.md).
enum class Feast : uint8_t { None, Nicholas, Christmas, NewYear, Befana, Halloween, Easter, Valentine, Spring, Harvest, Birthday, Count };

struct Feasting {
  Feast which = Feast::None;
  int up = 0;         // things put up so far, a day each, 1..7
  bool eve = false;   // the evening the visitor comes
  bool today = false; // the feast itself
};

// From the stick's date and your birthday (0: not set). No date, no feast.
Feasting feasting(const Clock &now, bool dated, int bmo = 0, int bday = 0);
inline Feasting feasting(const Input &in) { return feasting(in.now, in.dated, in.owner_mo, in.owner_day); }

// F3: who is here to be greeted: 18:00 to 21:00 on the eve, the bunny on Easter morning. None once he has had the present.
Feast visitor(const Game &g, const Input &in);
Feast owed(const Game &g, const Input &in);      // F4: the morning after, and nobody said hello
Feast left_by(const Game &g, const Input &in);   // the trace: the morning after, with the present had
void give(Game &g, const Clock &now, Feast which);  // F6: sweets and shells, once a feast a year

// F7: five eggs lie on the island on Easter Sunday. He finds them when you walk him over them.
constexpr int EGGS = 5;
float egg_at(int k);  // where on the island
bool egg_hunt_on(const Input &in);
bool egg_found(const Game &g, const Clock &now, int k);
int find_egg(Game &g, const Clock &now, float x);  // how many he has, if this step found one, else 0

// The one who comes, what they leave and the fireworks (core/decor.cpp).
void feast_guest(draw::Canvas &c, Feast which, int x, float t);
void feast_trace(draw::Canvas &c, Feast which, int x);
void feast_egg(draw::Canvas &c, int x, int k);  // egg k, waiting in the grass
void fireworks(draw::Canvas &c, int x0, int x1, int y0, int h, float t);

// What is up (core/decor.cpp): `shown` things, outside round his house at screen x `hx`, and in the room.
void feast_outside(draw::Canvas &c, Feast which, int shown, int hx, int lv, bool night, float t);
void feast_room(draw::Canvas &c, Feast which, int shown, int cam, int hearth, int lv, float t);
void feast_lighthouse(draw::Canvas &c, Feast which, int shown, int x, float t);  // x: its middle on screen
// The town, given where each place is on screen.
void feast_street(draw::Canvas &c, Feast which, int shown, int cafe, int bakery, int fruit, int square, int door, float t);
