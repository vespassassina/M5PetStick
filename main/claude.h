#pragma once
#include "../core/claude.h"
// Bluetooth to the Claude desktop app: it writes, the stick listens. Encrypted, paired once with a code shown on the stick.
struct Heard {
  double age = -1;   // seconds since the last beat, below 0: not connected
  Said last;
  int code = -1;     // to type on the computer, 6 digits; below 0: none
};
bool claude_start(int battery, bool usb);  // takes about a tenth of a second
void claude_stop();
bool claude_on();
Heard claude_heard();
void claude_tick(int battery, bool usb);   // once a second
void claude_forget();                      // all computers it was paired with
