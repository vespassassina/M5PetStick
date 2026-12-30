#pragma once
#include <cstdint>
#include <cstddef>

struct Game;
struct Input;

namespace journey {

constexpr int PLACES = 3;      // Alps, Sardinia, Rome and Pisa (extensible table)
constexpr int MAX_DAYS = 7;
constexpr int MAX_PICS = 12;   // trip pictures kept separately from the 48 user polaroids
constexpr int ACTS = 4;        // four activities per place
constexpr int MEALS = 2;       // two signature dishes per place

enum PlaceKind : uint8_t { Snow, Beach, OldCity, City, Hills, Wild };
enum Transport : uint8_t { Train, Boat, Plane };
enum SlotKind : uint8_t { Transit, Sleep, Breakfast, Activity, Lunch, Nap, Dinner, Evening };
enum Afterglow : uint8_t { NoGlow, Tan, RedNose };

struct PlaceDef {
  const char *id;              // hub diary / slug: "alps", "sardinia", "italy"
  const char *name;            // display name
  PlaceKind kind;
  Transport transport;
  int8_t tz_offset;            // hours from UTC (Alps/Sardinia/Italy = +1)
  uint8_t afterglow;           // Tan or RedNose
  const char *acts[ACTS];      // 0..1 bold/lively, 2..3 curious/calm
  const char *meals[MEALS];
  const char *landmark;
  const char *thread_seek;     // story thread
  const char *thread_found;
};

struct Trip {                  // saved in Save V10 (~40 bytes)
  int64_t start = 0;           // start timestamp (seconds)
  uint32_t seed = 0;           // deterministic plan seed
  uint32_t elapsed = 0;        // seconds elapsed since start (capped at days * 86400)
  uint16_t choices = 0;        // 2 bits/day * 7 days = 14 bits: user or auto choice
  uint16_t asked = 0;          // 14 bits: whether user answered that slot
  uint16_t last_end_day = 0;   // day of life when last long trip ended (for 7-day cooldown)
  uint8_t active = 0;          // 0 = none, 1 = travelling, 2 = called home (ends that evening)
  uint8_t place = 0;           // index into places table (0..PLACES-1)
  uint8_t days = 0;            // 1..MAX_DAYS
  uint8_t transport = 0;       // Transport
  uint8_t call_day = 0;        // day index (0..6) when called home
  uint8_t start_hour = 9;      // local hour at destination when trip began (0..23)
  uint8_t with_family = 0;     // 1 if family came along
  uint8_t afterglow = 0;       // Afterglow (lasts 1 day after return)
  uint8_t souvenirs = 0;       // bitmask of long-trip souvenirs
  uint8_t dishes = 0;          // bitmask of learnt dishes
  uint8_t left_need[4] = {};   // hunger, energy, fun, love when he left (TR3)
  uint8_t pics_synced = 0;     // last synced picture checkpoint (day * 5 + slot)
  uint8_t spare = 0;
};
static_assert(sizeof(Trip) == 40, "journey::Trip is 40 bytes");

struct Pic {                   // 24 bytes: compact description of a trip photo
  uint32_t seq = 0;            // 0 = empty, >0 = monotonically increasing
  uint8_t place = 0;           // 0..PLACES-1
  uint8_t kind = 0;            // SlotKind
  uint8_t thing = 0;           // activity/meal/twist index
  uint8_t day = 0;             // 0..6
  uint8_t hour = 0;            // local hour 0..23
  uint8_t score = 0;           // higher = kept when > MAX_PICS
  uint8_t flags = 0;           // bit 0: sent, bit 1: user-taken, bit 2: night, bit 3: thread/twist
  uint8_t kin = 0;
  char line[12] = {};          // short caption (up to 11 chars + NUL)
};
static_assert(sizeof(Pic) == 24, "journey::Pic is 24 bytes");

struct Album {
  uint32_t next_seq = 1;
  Pic pic[MAX_PICS] = {};
};

struct Moment {
  SlotKind kind = Activity;
  uint8_t day = 0;             // 0..6
  uint8_t hour = 0;            // local hour 0..23 at destination
  uint8_t thing = 0;           // activity (0..3), meal (0..1), or twist
  uint8_t twist = 0;           // 0 = none, 1..7 daily small event
  bool night = false;
  bool thread_end = false;     // last day story resolution
  bool thread_found = false;
  const char *caption = "";    // short line for emote/HUD
};

const PlaceDef &place_def(int idx);
int local_hour(const Trip &t, uint32_t elapsed_sec, int tz_delta_hours = 0);
bool can_start(const Game &g, const Input &in);
bool start(Game &g, const Input &in, int place, int days);
bool active(const Game &g);
bool asking_choice(const Game &g);
void choose(Game &g, int opt);               // 0 or 1
bool call_home(Game &g);                     // comes home that evening
Moment at(const Game &g, uint32_t elapsed_sec);
Moment now(const Game &g);
void advance(Game &g, float seconds, bool quiet);  // advances elapsed, syncs pics, ends trip when due
void snap(Game &g, bool by_user);            // records current moment into the 12-slot trip album
int pic_count(const Game &g);
void mend(Trip &t, Album &a);                // sanitize after loading save

}  // namespace journey
