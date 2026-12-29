#pragma once
#include "brain.h"
// The line to AgentChan. Both calls block: they run in the network task, on a joined Wi-Fi.
enum class Paired : uint8_t { Yes, Code, Gone };  // Code: it said no. Gone: nothing sensible answered
Paired desk_pair(Brain &b, const char *code);
enum class Ended : uint8_t { Left, Cut, Refused };  // Refused: the token is not good any more
struct Line {
  bool (*leave)();                              // asked several times a second
  bool (*take)(Frame what, const Mail &m);      // false: no room, it is not acknowledged
  int (*tell)(char *out, size_t cap);           // the next thing to say, 0: nothing
  void (*told)();                               // and it was sent
  void (*up)();                                 // the brain answered
};
Ended desk_talk(const Brain &b, const Line &l);
