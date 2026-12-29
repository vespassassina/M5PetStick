#pragma once
#include "web.h"
// Wi-Fi: fetches time and weather, and serves the setup page on the stick's own network.
// Everything here returns at once; the work happens in a task of its own.
#define SETUP_SSID "Stickagotchi"
#define SETUP_URL "http://172.29.71.1"  // not 192.168.x: a home router may use that
enum class Step : uint8_t { None, Busy, Ok, Wifi, Pass, Place, Sky };  // the last four: what went wrong
struct News {
  bool settings = false, time = false, sky = false;  // what is new; the time is in the system clock
  Settings s;
  Sky now = Sky::Clear;
};
void net_start(const Settings &s);
void net_fetch();                 // needs a network in the settings
void setup_open(int password);    // 8 digits
void setup_close();
bool setup_up();                  // the stick's own network can be joined
bool setup_joined();              // and somebody has
Step setup_step();
bool net_busy();                  // do not sleep now
bool net_news(News &n);           // true once for each
