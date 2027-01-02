#pragma once
#include <cstdint>
// A whole life: who hatches, how he grows, whom he meets, and how he leaves.
constexpr int SPECIES = 8, COATS = 4, CITIES = 8, FRIENDS = 4, PAST = 8, KIDS = 3, HOBBIES = 6;
using Kin = uint8_t;          // species * COATS + coat
constexpr Kin NOBODY = 0xFF;
constexpr int GOLDEN = 3;     // coats: plain, spotted, socks, golden
constexpr float SCHOOL = 405, SHIP = 196, GARDEN = 358, SCOPE = 490, PLANE = 588, EASEL = 244, MEADOW = 440;  // where things are
enum Stage : uint8_t { Baby, Toddler, Pupil, Teen, Grown, Elder };
enum class Hobby : uint8_t { Paint, Garden, Kite, Guitar, Stars, Fly };
struct Life {                 // saved as it is
  uint8_t coat = 0;
  uint8_t house = 0;          // the home level those before him left
  uint8_t stage = Baby;       // the last one he had a party for
  uint8_t stars = 0;          // from school
  uint8_t caps = 0;           // square ones, on the wall
  uint8_t ship = 0;           // it waits
  uint8_t nobody = 0;         // only the house: an egg is still to be chosen
  Kin sweet = NOBODY;         // the one he loves
  uint8_t dates = 0;
  Kin friends[FRIENDS] = {NOBODY, NOBODY, NOBODY, NOBODY};
  uint8_t close[FRIENDS] = {};  // visits so far
  Kin past[PAST] = {NOBODY, NOBODY, NOBODY, NOBODY, NOBODY, NOBODY, NOBODY, NOBODY};  // in space, oldest first
  uint8_t pasts = 0;
  uint8_t kids = 0;
  Kin kid[KIDS] = {NOBODY, NOBODY, NOBODY};
  Kin heir[KIDS] = {NOBODY, NOBODY, NOBODY};  // whose looks the next eggs have
  uint8_t cities = 0;         // a bit for each he has been to
  uint8_t hobby[HOBBIES] = {};  // times
  uint8_t paints = 0;         // on the wall
  uint8_t photo = 0;          // he took one on this trip
  uint16_t kid_day[KIDS] = {};  // the day of his life each egg was laid, from 1
  uint16_t lesson = 0;        // the date of the last one
  uint16_t date_day = 0;      // and of the last time out together
  uint16_t wed = 0;           // the day of his life, from 1
  uint16_t year = 0;          // the last New Year he danced into
};
constexpr float FEAST = 20, HOBBY_TIME = 12, FLIGHT = 30, LANDING = 3;  // seconds
constexpr int FLY_STARS = 20;
constexpr int FOND = 4, DATES = 3, EGG_DAYS = 2;  // visits before he falls in love, dates before a wedding, days before an egg
struct Game;
struct Song;
struct Input;
enum class Go : uint8_t;
enum class Group : uint8_t;
enum class Scene : uint8_t;
int stage(const Game &g);
float pet_months(const Game &g);  // 1 human day = 3 pet months
float pet_years(const Game &g);   // 4 human days = 1 pet year
Kin kin(const Game &g);
bool can(const Game &g, const Input &in, Go what);   // is it in the bottom button's row
uint32_t grown_into(const Game &g);  // bit by Go: his, today or not. Told to the Hub
int row(const Game &g, const Input &in, Go *out);    // all of that, returns how many
int row(const Game &g, const Input &in, Group group, Go *out);  // one group of it, in menu order
Group group_of(Go what);
uint16_t today(const Game &g, const Input &in);      // a number for each date, never 0; his own days if the clock was never set
int answer(const Game &g);                           // of the sum on the board
void lay(Game &g);                                   // the eggs to choose from
void leave(Game &g);                                 // for space: the house, the stars and the eggs stay
void celebrate(Game &g);                             // a new stage of his life
bool scene_update(Game &g, const Input &in, float dt, bool a, bool b, bool c);  // true while one plays
bool dark(const Input &in);                          // outside
bool outdoors(const Game &g, Go what);               // not in a storm
void feast(Game &g);                                 // a party: friends, balloons, cake
void feast_over(Game &g);
Kin meet(Game &g);                                   // someone new, a friend from now on
int friends(const Game &g);
int closeness(const Game &g, Kin k);                 // visits so far
void company(Game &g, const Input &in, float dt);    // friends come, play and go
void visit(Game &g, bool night, Kin who);
void play(Game &g, Hobby h, const Song *own = nullptr);   // own: your tune, for the guitar
void playing(Game &g, float dt);
bool pastime(Game &g, const Input &in);              // he picks one himself
int tunes_known(const Game &g);                         // 1..FREE_TUNES, more as he plays
int knack(const Game &g, Hobby h);                   // 0..2, how good he is at it
bool flies(const Game &g);                           // this trip is by plane, not by boat
bool in_town(const Game &g);                         // he is there: time for a photo
bool mated(const Game &g);
bool on_date(const Game &g);                         // the one he loves is here
int young(const Game &g);                            // children, eggs not counted
constexpr int GUESTS = 3;
int party_guests(const Game &g, Kin out[GUESTS]);          // the closest friends, how many come
enum class Turn : uint8_t { Dance, Song, Ball };     // what a party does, in this order
Turn party_turn(const Game &g);                      // with no company it stays Dance
int party_step(const Game &g);                       // the line dance: how far all of them step aside
int kid_age(const Game &g, int i);                   // days since it hatched, below 0: an egg
void gather(Game &g);                                // his family stands round him at once
void follow(Game &g, float dt);                      // and walks after him
void family(Game &g, bool quiet); // a wedding, eggs, children
void share(Game &g);                                 // played together: it does more, and the friend counts it once
void goodbye(Game &g);                               // the visitor goes; however short, it counts
void run_errand(Game &g, float dt);
float star_time(int i);                              // when the plane is where the star is,
float star_height(int i);                            // and how high that is
void begin_scene(Game &g, Scene s);
void end_scene(Game &g);
enum class Festival : uint8_t { None, NewYear, Valentine, SpringBreak, Easter, BeachDay, Halloween, Harvest, Christmas, PetBirthday, OwnerBirthday };
Festival festival(const Game &g, const Input &in);
enum class Evo : uint8_t { None, Professor, Captain, Rockstar, Astral, Chef };
Evo evolution_form(const Game &g);
const char *evo_name(Evo e);
bool is_shiny(uint32_t id);
