#pragma once
#include "../core/claude.h"
#include "../core/pack.h"
// Bluetooth to the Claude desktop app: it writes, the stick listens. Encrypted, paired once with a code shown on the stick.
struct Heard {
  double age = -1;   // seconds since the last beat, below 0: not connected
  Said last;
  int code = -1;     // to type on the computer, 6 digits; below 0: none
  long long time = 0;  // its clock, as last said
  int tz = 0;
};
bool claude_start(int battery, bool usb);  // takes about a tenth of a second
void claude_stop();
bool claude_on();
Heard claude_heard();
void claude_tick(int battery, bool usb, int mv, int lvl);  // once a second
bool claude_decide_send(const char *id, bool allow);     // your answer to its Ask; false: not sent
const PackFace *claude_face(Mood m, float dt);  // the character it sent, now; null: no room for one
void claude_forget();                      // all computers it was paired with
