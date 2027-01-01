#pragma once
#include <cstddef>
#include <cstdint>
#include "brain.h"
#include "game.h"
// What the setup page and the weather service say, read with care. No device code here.
struct Settings {  // stored as it is: a change of layout needs a new version
  uint8_t version = 3, bright = 2, sound = 1, located = 0;  // bright 1..3
  int16_t sleep = 60, rise = 7 * 60, set = 19 * 60, claude = 0;  // claude: listen for it over Bluetooth
  int32_t shift = 0;  // seconds from the Central European wall clock
  float lat = 0, lon = 0;
  char ssid[33] = {}, pass[65] = {}, place[64] = {}, found[64] = {};  // found: as inside a JSON string
  uint8_t weather = 1, clock = 1;  // shown outside; since version 2, in what was padding
  uint8_t moods = 1, names = 1;  // he can be cross or sad; menus say what is picked. Since version 3
};
bool valid(const Settings &s);
void upgrade(Settings &s);  // one kept by an older program
bool load_settings(const void *blob, size_t len, Settings &s);  // as kept in flash; false leaves s alone
void moved(Settings &s, const char *was);            // the town may have changed: forget what was found for the old one
bool fetched(Settings &now, const Settings &got);    // takes what the network learnt; false: it was about another town
struct Form {
  Settings s;
  int64_t utc = 0;   // the phone's own clock, 0 if none
  int offset = 0;
  Brain brain;       // without a token: to be paired with the code
  char code[10] = {};
};
bool parse_form(const char *body, size_t len, Form &f);                // on top of f; false leaves f alone
int form_tune(const char *body, size_t len, char out[TUNE_TEXT]);      // the guitar tune: 0 not sent, 1 fine (empty: forget it), -1 he cannot read it
constexpr int NO_TEMP = -1000;
struct Report { Sky sky; int rise, set, offset; int temp = NO_TEMP, hum = -1; };
Sky sky_of(int wmo);
bool parse_weather(const char *json, Report &r);
bool parse_place(const char *json, Settings &s);                       // fills lat, lon, found
bool json_text(const char *in, char *out, size_t cap);                 // with its quotes
bool url_text(const char *in, char *out, size_t cap);
size_t dns_answer(uint8_t *packet, size_t len, size_t cap, const uint8_t ip[4]);  // 0: do not answer
