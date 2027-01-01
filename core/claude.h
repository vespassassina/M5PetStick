#pragma once
#include <cstddef>
#include <cstdint>
// What the Claude desktop app says over Bluetooth: one JSON object a line. 
constexpr size_t CLAUDE_LINE = 4608;  // a longer line is dropped
enum class Claude : uint8_t { Off, Idle, Working, Waiting, Done };  // Waiting: for you
struct Ask {         // a permission it is waiting for
  char id[80] = {};  // empty: nothing to decide
  char tool[28] = {};
  char hint[160] = {};
  bool cut = false;  // the hint is longer than this
};
constexpr int CLAUDE_LINES = 6;  // of its log, newest first
struct Said {
  char cmd[12] = {};   // it wants an answer
  bool beat = false;   // the counts are there
  int total = 0, running = 0, waiting = 0;  // sessions
  Ask ask;
  char msg[40] = {};
  char entries[CLAUDE_LINES][40] = {};
  int lines = 0;
  long long tokens = 0, today = 0;
  char name[24] = {};          // for "name" and "owner"
  long long time = 0;          // seconds since 1970, 0: not said
  int tz = 0;                  // seconds east of it
};
bool claude_line(const char *p, size_t len, Said &s);  // false: not one whole object
struct Self {
  const char *name; int battery; bool usb; unsigned up, heap;
  int mv = 0, ma = 0, appr = 0, deny = 0, vel = 0, nap = 0, lvl = 1;  // the app wants all of them
  const char *owner = "";
};
int claude_answer(const Said &s, const Self &me, char *out, size_t cap);  // with its newline; 0: say nothing
int claude_decide(const char *id, bool allow, char *out, size_t cap);  // the answer to an Ask; 0: none
struct Reader {  // puts lines together from pieces
  char *buf;           // of CLAUDE_LINE
  size_t n = 0;
  bool over = false;   // too long: nothing until the next line
  template <class F> void feed(const char *p, size_t len, F f) {
    for (; len; p++, len--) {
      if (*p == '\n') { if (!over && n) f(buf, n); n = 0; over = false; }
      else if (n < CLAUDE_LINE) buf[n++] = *p;
      else over = true;
    }
  }
};
struct Watch { int running = 0, waiting = 0; double done = -100; bool on = false; };
Claude follow(Watch &w, const Said &last, double age, double now);  // age: seconds since the last beat, below 0 when not connected
