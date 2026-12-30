#pragma once
#include <cstdint>
// Who he is, as a tree. docs/specs/personality.md
struct Game;
namespace tree {
enum class Feed : uint8_t {  // what a twig grows from, see twigs.def
#define W(id, why) id,
#define T(id, name, parent, feed)
#include "twigs.def"
#undef W
#undef T
  Count
};
enum Limb : uint8_t { TEMPER = 250, SKILL, HOBBY, TASTE, MIND };  // the five, as parents
namespace id {
enum : uint8_t {
#define W(i, why)
#define T(i, name, parent, feed) i,
#include "twigs.def"
#undef W
#undef T
  Count
};
}
struct Thing { const char *name; uint8_t parent; Feed feed; };
enum class From : uint8_t { Born, Lived, Before };
struct Twig {
  uint8_t thing;
  int8_t s;       // 0 .. 100, below 0 a dislike
  uint16_t when;  // From in the top two bits, the day it showed below; day 0: not yet
  int day() const { return when & 0x3fff; }
  From from() const { return From(when >> 14); }
};
constexpr int CAP = 64;
struct Tree {  // saved as it is
  uint8_t n = 0, spare = 0;
  uint8_t fed[CAP / 4] = {};  // two bits a slot: times today
  Twig twig[CAP] = {};
};
const Thing &thing(int id);
int depth(int id);                        // 2 branch .. 4 leaf; 1 is the limb itself
const char *why(const Twig &t);
void feed(Game &g, Feed f);               // it happened
void born(Game &g);                       // from his number
void from_before(Game &g);                // a pet older than the tree
void day(Game &g);                        // a day went by
void mend(Tree &t);                       // nothing loaded can hurt
const Twig *find(const Game &g, int id);  // shown ones only
int strength(const Game &g, int id);      // 0 if not shown
int branches(const Game &g, int limb);    // shown twigs on a limb
int boughs(const Game &g);                // shown branches off the trunk, all limbs
}
