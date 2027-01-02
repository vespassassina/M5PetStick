#pragma once
#include "game.h"
#include "photo.h"
#include "save.h"
#include "song.h"
#include "web.h"
#include <cstddef>
#include <cstdint>
// What the stick tells the server, and what it hears back. See docs/specs/server.md.
// Nothing of this is said before the server says it is a Hub, so AgentChan never hears it.

enum class Tale : uint8_t { Petted, Fed, Played, Stuffed, Refused, Shaken, Woke, Friend, Place, Present, Count };
constexpr int TALES = 48;
constexpr long TALE_EVERY = 5 * 60;  // seconds: the same kind again

struct Entry { uint32_t n, at; uint8_t kind, place; char line[SAYS + 1]; };  // at: rtc seconds, 0 unknown
struct Diary { uint8_t version = 1, count = 0; uint32_t next = 1; Entry e[TALES] = {}; };  // waits for the server, oldest first
bool valid(const Diary &d);
struct Tells { bool seen = false, asleep = false, away = false, company = false, on_journey = false; uint8_t journey_place = 0; uint32_t last[int(Tale::Count)] = {}; };

// Reads and clears g.news and notes what changed. now: rtc seconds. true: the diary grew.
bool diary_watch(Diary &d, Tells &t, Game &g, uint32_t now);
void diary_got(Diary &d, uint32_t n);
int news_json(const Diary &d, uint32_t now, char *out, size_t cap);  // the oldest one, 0: none or no room

struct Stick { int battery; const char *fw; const Settings *s; long cfg_age; };  // cfg_age: below 0, not changed here
int pet_json(const Game &g, const Stick &k, char *out, size_t cap);  // 0: there is no one yet
int tree_json(const Game &g, char *out, size_t cap);                 // his shown twigs; 0: no one, or no room

struct HubMsg {
  enum Kind : uint8_t { Other, Hello, WantSave, WantShot, Got, Have, Set, Load, Come, Act, Made, Place, Card, Control, Visit, Tune } kind = Other;
  uint32_t n = 0;                                       // seq or n
  int bright = -1, sound = -1, sleep = -1, claude = -1, weather = -1, clock = -1, moods = -1, names = -1;  // -1: not sent
  bool has_town = false;                                // for Kind::Set: the town is in data
  uint8_t act = 0, emote = 0, sfx = 0;                  // for Kind::Act (fixed list)
  char say[SAYS + 1] = {};
  uint8_t made_k = 0, made_w = 0, made_h = 0;           // for Kind::Made (Sprint 15)
  uint8_t made_px[24 * 24] = {};
  uint32_t place_seed = 0;                              // for Kind::Place (Sprint 20)
  uint16_t place_wall = 0, place_floor = 0, place_acc = 0;
  uint8_t place_by = 0;
  char place_name[25] = {};
  char card_text[49] = {};                              // for Kind::Card (S5.6)
  uint8_t ctrl_cmd = 0;                                 // for Kind::Control (Level 5 AgentChan)
  uint32_t ctrl_arg = 0;
  uint8_t visit_kin = 0;                                // for Kind::Visit (stick-to-stick visit)
  uint8_t data[SAVE_SIZE] = {};                         // a save, or the ringtone text (Kind::Tune) or the town (Kind::Set); "" = forget it
  size_t len = 0;
};
bool read_hub(const char *p, size_t len, HubMsg &m);  // false: not one of the server's
bool apply_set(const HubMsg &m, Settings &s);         // true: something changed
bool apply_act(Game &g, const HubMsg &m);             // SV7: executes only when idle & allowed
bool apply_made(Game &g, const HubMsg &m);            // SV9: equips/places a Maker item
bool apply_place(Game &g, const HubMsg &m);           // Sprint 20: launches verified solvable AI place
bool apply_card(Game &g, const HubMsg &m);            // S5.6: sets written postcard caption
bool apply_ctrl(Game &g, const HubMsg &m, const Song *own = nullptr);  // own: your tune.  Level 5: AgentChan game/pet/StackChan/HA control
bool apply_visit(Game &g, const HubMsg &m);           // Stick-to-stick visit: another real pet drops by
void push_to_talk(Game &g, bool active);              // Level 5: explicit Push-to-Talk (no wake word)

constexpr size_t CHUNK = 1024, CHUNK_HEAD = 9;
int shot_json(const Shot &s, char *out, size_t cap);
size_t shot_chunk(uint32_t seq, uint32_t offset, const uint8_t *data, size_t n, uint8_t *out);  // out: CHUNK_HEAD + n
int save_json(const uint8_t *save, size_t n, char *out, size_t cap);
