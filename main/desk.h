#pragma once
#include "brain.h"
// The line to AgentChan, or to the Hub: same doors. Both calls block: they run in the network task, on a joined Wi-Fi.
enum class Paired : uint8_t { Yes, Code, Gone };  // Code: it said no. Gone: nothing sensible answered
Paired desk_pair(Brain &b, const char *code);
enum class Ended : uint8_t { Left, Cut, Refused };  // Refused: the token is not good any more
constexpr int TELL_MAX = 1100;                  // the longest thing the stick says: a piece of a picture
struct Line {
  bool (*leave)();                              // asked several times a second
  bool (*take)(Frame what, const Mail &m);      // false: no room, it is not acknowledged
  int (*tell)(char *out, size_t cap, bool &binary);  // the next thing to say, 0: nothing
  void (*told)();                               // and it was sent
  void (*up)();                                 // the brain answered
  void (*hear)(const char *p, size_t len);      // whole messages that are not mail: a Hub's
};
Ended desk_talk(const Brain &b, const Line &l);
