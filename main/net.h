#pragma once
#include "brain.h"
#include "hub.h"
#include "web.h"
// Wi-Fi: fetches time and weather, keeps the line to the brain, and serves the setup page on the stick's own network.
// Everything here returns at once; the work happens in a task of its own.
#define SETUP_SSID "M5PetStick"
#define SETUP_URL "http://172.29.71.1"  // not 192.168.x: a home router may use that
enum class Step : uint8_t { None, Busy, Ok, Wifi, Pass, Place, Sky, Brain, Code };  // from Wifi on: what went wrong
struct News {
  bool settings = false, time = false, sky = false;  // what is new; the time is in the system clock
  Settings s;
  Brain brain;
  Report here;                   // with sky: the weather at the settings' place
  int city = -1;                 // the town there is from, -1: none
  Report there;
};
void net_start(const Settings &s, const Brain &b, const char *tune);
bool net_tune(char out[TUNE_TEXT]);  // true once for each new one
void net_fetch(int city = -1);    // needs a network in the settings; also the weather of this town
bool net_linked();                // the line to the server is up
void setup_open(int password);    // 8 digits
void setup_close();
bool setup_up();                  // the stick's own network can be joined
bool setup_joined();              // and somebody has
Step setup_step();
bool net_busy();                  // it has orders
bool net_awake();                 // do not sleep now
void net_stay(bool on);           // keep the line to the brain, if there is one
void net_moment(Moment m);        // tell it, now or when the line is back
Frame net_mail(Mail &m);          // Text or Visit, once for each; Other: nothing new
bool net_news(News &n);           // true once for each
// The Hub. The loop owns the pet and the diary; the line only carries. Pictures it takes from the film itself.
void net_hub_pet(const char *json, long cfg_at);  // cfg_at: seconds since the start, -1: not changed here
void net_hub_tree(const char *json);              // sent when it changes, and again after a new line
void net_hub_news(uint32_t n, const char *json);  // the oldest that waits, 0: none
void net_hub_say(const char *json);               // once; lost if there is no line by the time there are three
uint8_t *net_voice_buf();                          // VOICE_MOST bytes for what he hears; nullptr: the last is still on its way
void net_voice_send(size_t len);                   // in pieces, to the Hub
bool net_voice_lost();                             // true once: no line took it
bool net_hub(HubMsg &m);                          // Got, Set, Load, WantSave
void net_settings(const Settings &s);             // they changed here
