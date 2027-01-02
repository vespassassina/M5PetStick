#pragma once
#include <cstdint>
#include "claude.h"
#include "clock.h"
#include "life.h"
#include "song.h"
#include "tree.h"
#include "journey.h"
#include "shop.h"
#include "street.h"
#include "arcade.h"
#include "ride.h"
#include "place.h"
#include "cave.h"
#include "activity.h"
constexpr int W = 240, H = 135, WORLD = 720, MAX_APPLES = 4;
constexpr int ROOM = 480;  // indoors, and where he stands there
constexpr float DOOR = 40, SOFA = 122, FIRE = 196, SHELF = 288, STOVE = 352, BED = 430, HUT = 286;  // HUT: the door from outside
constexpr float DOOR_TIME = .8f;
constexpr float JETTY = 655;  // where the boat waits
constexpr float STALL = 612;  // the beach shell stall
constexpr float VILLAGE_GATE = 64;  // left of the island, to the village
constexpr float POND = 514;   // where he sits to fish
constexpr int CITY = 5;       // the first one: a place he flies to
constexpr int FINDS = 12, NOWHERE = 4;  // three finds from each of four places: reef, volcano, jungle, ice
constexpr int FIND_AT[FINDS] = {78, 102, 158, 182, 206, 346, 370, 394, 418, 482, 506, 590};  // each has its place on the island
enum class Screen : uint8_t { Eggs, Hatch, Island, Clock, Setup, Mail, Album, Ask, Buddy };
struct PackFace;  // pack.h
enum class Tool : uint8_t { Apple, Hand, Ball };
enum class Go : uint8_t { None, Door, Boat, Dance, Fish, School, Party, Date, Paint, Garden, Kite, Guitar, Stars, Fly, Trip, Space, Album, Holiday, Shop, Wardrobe, Village, Play, Ride, Visit, Activity, Buddy, Count };  // the bottom button: what you two do
enum class Group : uint8_t { Home, Play, Friends, Travel, Town, Count };  // its first level
enum class Want : uint8_t { None, Food, Rest, Play, Love };
enum class Feeling : uint8_t { Fine, Hungry, Tired, Angry, Sad, Lonely, Bored };  // what is wrong, worst first
// Small shows when all is well. The first four are for you: he knows you are there.
enum class Aside : uint8_t { None, Wave, Knock, Breath, Peek, Butterfly, Sneeze, Dizzy, Camera, Selfie };
enum class Snap : uint8_t { None, You, Him };  // who took the picture
struct Shot;  // photo.h
float aside_length(Aside a);
enum class Sky : uint8_t { Clear, Clouds, Overcast, Fog, Rain, Snow, Storm };
enum class Link : uint8_t { None, Busy, Ok, Bad };  // to your Wi-Fi
enum class Sound : uint8_t { None, Egg, Eat, Happy, No, Hungry, Tired, Bored, Lonely, Chat, Night, Hello, Gift, Dance, Ask, Bite, Mail, Launch, Snap, Burp, Happy2, Happy3, Happy4, Dance2, Dance3, Purr, Purr2, Sing, Yip, Proud, Count };
enum class Act : uint8_t { Sofa, Fire, Shelf, Stove, Out, Dance, Count };  // what he can learn to like
enum class Moment : uint8_t { Hatched, Grew, Sailed, Returned, Found, Misses, Wed, Baby, Party, Space, Count };  // what a friend hears of
enum class Emote : uint8_t { None, Shades, Love, Star, Laugh, Wow, Angry, Tear, Sweat, Music, Question, Idea, Stuffed, Count };
constexpr int SAYS = 16, EVENTS = 16, CRITTERS = 12;  // letters he can say at once; kinds of Event; Pokéwalker critters
extern const char *const CRITTER_NAME[CRITTERS];
constexpr float COOL = 3.5f;           // seconds with the glasses on
enum class Scene : uint8_t { None, School, Space, Fly, Shop, Wardrobe, Village, Arcade, Ride, FriendHouse, Place, Cave, Activity };
enum class Keep : uint8_t { Egg, Apple, Ball, Heart, Storm, Snow, Star, Photo };  // on his shelf
struct Outside {                // the weather and the time where he is
  bool known = false, weather = false;  // sky and air are right; show them
  Sky sky = Sky::Clear;
  int temp = -1000, hum = -1;   // below -999, below 0: not known
  int minute = -1;              // of the day, there; -1: do not show
};
struct Input {
  bool a = false, b = false, c = false;  // held; c is the bottom button
  bool shake = false;
  bool pocket = false;  // shaken on and on: he is carried, not teased
  bool clap = false, blow = false;       // mic reactions (StickC Plus2 / Stick S3)
  float tilt = 0;             // -1..1, positive = right side down
  int hour = 12;              // local
  Clock now;                  // local
  bool dated = true;          // false: the clock was never set
  int battery = 100;          // percent
  int rise = 7 * 60, set = 19 * 60;  // sun, local minutes
  Sky sky = Sky::Clear;
  bool south = false;         // of the equator
  Outside out;
  bool linked = false;        // the line to the server is up
  const char *mail = nullptr;   // the oldest one not read yet,
  int unread = 0;               // and how many there are
  const uint8_t *qr = nullptr;  // on Screen::Setup: what to scan,
  int code = 0;                 // the password of the stick's own Wi-Fi, 8 digits,
  Link link = Link::None;       // and how it went
  Claude claude = Claude::Off;  // what the one on your computer is up to
  int pair = -1;                // the code to type there, 6 digits, below 0: none
  const Said *said = nullptr;   // its last word,
  const PackFace *face = nullptr;   // and the character it sent, now
  const Ask *ask = nullptr;     // it wants your yes or no
  int steps = 0;                // walked since the last picture
  int photos = 0;                    // in the album
  const uint16_t *photo = nullptr;   // the one open, W x H,
  const Shot *shot = nullptr;        // and when it was
  const uint16_t *thumb = nullptr;   // the one coming out
  const Song *own = nullptr;         // the tune you gave him
  uint8_t owner_mo = 0, owner_day = 0;  // owner's birthday (1..12, 1..31; 0 = unset)
  bool face_down = false, flick_cast = false, flick_yank = false, dock = false;  // Sprint 28 sensors & Desk Dock
  int beat_bpm = 0;  // Sprint 28.3: detected music tempo (60..200 BPM)
};
struct Apple { float x, y; bool on; bool in = false, thrown = false; float vx = 0, vy = 0; uint8_t kind = 0; };  // kind: which food; in: it lies indoors; thrown: by you, so he goes for it
struct MadeThing { uint8_t kind = 0, w = 0, h = 0; uint8_t px[24 * 24] = {}; };  // Sprint 15: custom hat/toy/furniture from Maker
struct CustomPlace { uint32_t seed = 0; uint16_t wall = 0, floor = 0, accent = 0; uint8_t by = 0; char name[25] = {}; };  // Sprint 20: AI place
enum class Play : uint8_t { None, Pass, Chase };  // games for two that need their own steps
struct Ball { float x, y, vx, vy, home; bool on, held; };
// Five numbers, drawn when the egg opens; each makes one part of him and his world his own.
// They come from his number (Game::id), so nothing more is saved. Without one all is as it was.
enum class Gene : uint8_t { Voice, Tree, World, Life, Manners };
enum class Mood : uint8_t;
enum class Build : uint8_t { Plain, Chubby, Slim, Athletic };  // how he is kept

struct Game;
uint32_t gene(const Game &g, Gene which);       // 10000..99999, 0 for none
uint32_t dice(uint32_t seed, uint32_t salt);    // the same throw every time
float pace(const Game &g, Gene which, int what);  // 0.7..1.3: how long he takes, 1 for none
constexpr float SWEEP = .25f;
constexpr int ITEMS[3] = {6, 4, 4};  // foods, ways to pet him, toys: see Tool
enum class Quirk : uint8_t { Bouncy, Dawdler, Grumpy, Sleepyhead, Chatterbox, Foodie };
struct Game {
  Screen screen = Screen::Eggs;
  int species = 0;            // Pip, Ember, Bubble, Clover, Plum, Pebble, Buzz, Mochi
  float hunger = 65, energy = 10, fun = 40, love = 30;  // wants: 0 content .. 100 badly
  float lonely = 0, bond = 60, temper = 0;  // hidden: how alone, how much he loves you, how cross (not saved)
  Feeling felt = Feeling::Fine;             // what he last said of it
  bool moods = true, names = true;          // from Settings: may he be cross or sad; name what the menu has picked
  float x = WORLD / 2, goal = WORLD / 2;
  int dir = 1;
  bool front = false;         // faces you
  bool asleep = false, moving = false, nap = false;
  float t = 0, hatch = 0, wait = 0, hold = 0;
  float eat = 0, heart = 0, refuse = 0, smile = 0, greet = 0, sulk = 0, hug = 0, tools = 0;  // seconds left
  float full = 0, stuffed = 0;  // 0..100, eaten without hunger; seconds he can not move for it
  float grass = 0;            // 0 short .. 1 long, after a long absence
  bool inside = false;        // at home; x then runs along the room
  bool cross = false;         // on his way to the other side of the door
  bool care = false;          // what he does now is because nobody came
  uint8_t gift_year = 0; uint16_t gifts = 0;  // feast presents had this year, a bit a Feast
  bool presented = false;     // one was just given, for the diary (not saved)
  float carry = 0;            // seconds left with the box of decorations
  uint16_t boxed = 0;         // the day (month*100+day) he last carried it (not saved)
  float door = 0, doing = 0, party = 0, found = 0, talk = 0;  // seconds left
  float chat = 20;            // until he says something
  Want said = Want::None;
  bool goodnight = false;
  double life = 0;            // seconds since he hatched
  uint16_t fed = 0, fetched = 0, petted = 0;
  float weight = 0, fit = 0;  // -100 thin .. 100 fat; 0..100 trained
  uint8_t kept = 1;           // a bit for each Keep
  uint8_t seen = 0;           // the home level he has shown you
  Keep gift = Keep::Egg;      // the one just found
  Tool tool = Tool::Apple;
  bool sub = false;           // in a tool's own row
  bool back = false;          // and on the arrow that leaves it
  float sweep = 0;            // seconds left of that row sliding in, or off
  uint8_t item[3] = {};       // last used in each
  float toy_t = 0, pet_t = 0;  // seconds left
  uint8_t toy = 0, petting = 0;  // which one, while it lasts
  uint8_t fond[HOBBIES] = {};  // 0 .. 100, hobbies petting taught him
  int8_t last_hobby = -1;     // what praise would go to, -1: an Act
  bool praised_day = false, sour = false;  // sour: Grumpy, not patted since he woke
  bool going = false;         // the row on show is the bottom button's
  Go pick = Go::Door, errand = Go::None;  // chosen in it, and what he is on his way to do
  float dance = 0, fade = 0;  // seconds left
  Play play = Play::None;     // a game with company, not saved
  float play_t = 0, play_from = 0, play_gap = 0, itch = 0;  // seconds left, where the chase began, how far the other one is, since they last began one
  bool play_yours = false, shared = false, began = false;  // you started it; counted for this friend; they started one
  float trip = 0, span = 0;   // seconds until he is back from sea, 0 at home; and of the whole trip
  uint8_t way[2] = {0, 1};    // the places he can choose from: top button, bottom button
  uint8_t place = NOWHERE;    // where he is sailing, or was last
  bool early = false;         // called back
  uint16_t finds = 0;         // a bit for each
  uint8_t card = 0;           // the postcard to show: find + 1, or FINDS + city + 1
  float snap = 0;             // the flash of his camera
  int8_t trait[3] = {};       // bold, lively, curious: -100 .. 100
  uint8_t habit[int(Act::Count)] = {};  // 0 .. 100, what petting taught him
  uint8_t form = 0;           // grown: 1 explorer, 2 homebody
  uint16_t cooked = 0, caught = 0, trips = 0;
  uint8_t trophies = 0;       // a bit for each kind of fish
  int casts = 0;              // left to do at the pond
  float line = 0, bite = 0;   // seconds until one bites, and to land it
  uint8_t haul = 0;           // the last fish: kind + 1
  float haul_t = 0;           // seconds to show it
  Act last = Act::Sofa;       // what he does or just did,
  float taught = 0, learnt = 0;  // seconds left to pet him for it, and to show that he learnt
  bool praised = false;       // petted for it already: once each time
  float guest = 0, guest_x = 0;  // seconds a visitor stays, and where he stands
  float mate_x = WORLD / 2, kid_x[KIDS] = {WORLD / 2, WORLD / 2, WORLD / 2};  // his family runs after him
  int mate_dir = 1, kid_dir[KIDS] = {1, 1, 1};  // where they look: 0 at you
  bool mate_moving = false, kid_moving[KIDS] = {};
  uint8_t young = 0;          // how many children he has shown you
  bool wedding = false;       // that is what the party is for
  Kin who = NOBODY;           // that visitor, NOBODY: the robot
  uint16_t today = 0;         // the date, for when nobody asks
  bool by_ship = false;       // he came from space
  float visitor = 20 * 60;    // seconds until the next friend comes
  bool feast = false;         // the party is a big one
  Hobby hobby = Hobby::Paint;
  float hobby_t = 0;          // seconds left of it
  const Song *song = nullptr; // what he plays on the guitar
  bool strum = false;         // set: start it, the caller clears it
  bool guest_in = false;      // indoors
  bool led_in = false;        // came in with him to paint, not saved
  int page = 0;               // of the mail being read
  uint8_t heard = 0;          // how many letters he has told you of
  Claude claude = Claude::Off;  // what he last knew of it
  bool work = false;          // sits with it, laptop out
  float cheer = 0;            // seconds left: it is done
  Life l;
  Kin nest[SPECIES + KIDS] = {0, 4, 8, 12, 16, 20, 24, 28};  // the eggs to choose from,
  int eggs = SPECIES, egg = 0;  // how many, and which one
  bool laid = false;          // they have their coats
  Scene scene = Scene::None;  // he is somewhere else for a minute
  float scene_t = 0;          // seconds since it began, at school since the sum was asked
  int sum = 0, right = 0;     // at school: which of three, and how many he knew
  uint8_t some = 0, more = 0, top = 0, bottom = 0;  // apples on the board, and the two answers
  bool minus = false, good = false;
  float height = 0, climb = 0;  // of his plane, 0 on the ground .. 1
  uint32_t got = 0;           // a bit for each star he flew through
  float told = 0;             // seconds to look at the answer
  float boards = 0;           // seconds he sits in the ship, waiting for you
  bool wasA = false, wasB = false, wasC = false;
  char asking[80] = {};     // Screen::Ask: which request is on it,
  char answered[80] = {};   // and the last one you answered
  float ask_t = 0;          // how long it has been looked at
  float sent_t = 0;         // "sent" shows
  int8_t decision = 0;      // for the device to send: 1 yes, -1 no
  float tap = -1;           // A is down: a short one listens
  float listen = 0;         // seconds of listening left
  float dizzy = 0, smitten = 0, hooray = 0;
  float jolt_t = 0;  // how long the shakes below can still be taken back
  int jolts = 0;     // shakes that made him cross  // on Screen::Buddy: shaken, a quick yes, 50K more tokens
  long long milestone = -1;  // the 50Ks counted, -1: none yet
  Screen from = Screen::Island;  // where Screen::Ask goes back to
  uint32_t rng = 12345;
  tree::Tree tree;    // who he is
  journey::Trip journey;
  journey::Album trip_album;
  float glow_t = 0;   // seconds left of post-trip tan or red nose
  shop::State shop;
  float shell_pop = 0, undo_t = 0, claude_work_t = 0;
  uint8_t shell_gain = 0, shop_idx = 0;
  uint16_t step_acc = 0;
  float village_x = 42, village_goal = 115, village_pause = 0, buzz_t = 0;
  uint8_t village_step = 0;
  arcade::State arcade;
  ride::State ride;
  uint16_t arcade_best[arcade::GAMES] = {};
  uint16_t arcade_day = 0;
  uint8_t arcade_shells = 0;
  char away_note[SAYS + 1] = {};  // highlight of what he did while the stick was off
  int8_t gift_box = -1;           // Sprint 12: wrapped gift item id sitting in front of him
  float gift_t = 0;               // seconds until he opens the gift box
  MadeThing made;                 // Sprint 15: active Maker item (persisted in NVS "made")
  bool made_dirty = false;
  CustomPlace custom_place;       // Sprint 20: latest AI place (persisted in NVS "cplace")
  char card_note[49] = {};        // S5.6: optional written postcard caption from Brain/Hub
  bool talking = false;           // Level 5 Push-to-Talk active (explicit press, no wake word)
  bool talk_dirty = false;        // set when talking state changes for device to notify Hub/AgentChan
  place::State walk;              // Sprint 18: walking in Paris, Rome, Pisa
  cave::State cave;               // Sprint 19: daily procedural cave
  activity::State activity;       // 24 mundane, common, fun & uncommon activities
  uint16_t outings = 0;           // whole ones taken, they open new places
  uint16_t place_finds = 0;       // 3 bits per walkable place (saved in V12)
  uint8_t pisa_visited = 0;       // Pisa visited flag (saved in V12)
  uint8_t sky_was = 255;  // the weather he last saw
  bool solo = false;  // fishing by himself: nothing gets away
  uint32_t id = 0;  // the pet's own number; 0 until he hatched
  bool unnumbered = false;  // loaded from a save older than the numbers
  Apple apples[MAX_APPLES] = {};
  Ball ball = {};
  Clock clock;                // being set, on Screen::Clock
  int field = 0;              // hour, minute, day, month, year
  // For the device to read and clear
  bool touched = false;       // something worth saving happened
  bool clock_set = false;
  bool mail_read = false;     // the oldest one, to the end
  uint16_t moments = 0;       // a bit for each Moment
  uint16_t news = 0;          // a bit for each Event, for the diary
  // For the device to set
  bool invited = false;       // the robot wants to come: when he has time
  Sound sound = Sound::None;
  bool speak_line = false;  // transient: play Animalese for g.says
  bool headphones = false;  // transient: wearing pixel headphones during music beat dance
  uint16_t critters = 0;    // Sprint 29.1: 12-bit Critter Dex bitmask (Save v13)
  uint16_t walk_bank = 0;   // Sprint 29.1: steps banked toward next 500-step wild encounter (Save v13)
  uint8_t wishes = 0;       // Sprint 29.2: shooting star wishes made (Save v13)
  int8_t wild_critter = -1; // transient: active wild critter index (0..11) or -1
  float wild_t = 0.f;       // transient: seconds left to befriend wild critter
  int8_t last_sky = -1;
  float rainbow_t = 0.f, star_t = 0.f, star_x = 0.f;
  bool moon_spirit = false;
  bool ir_fire = false;     // Sprint 32.1: transient trigger for GPIO19 IR Magic Wand
  float wand_t = 0.f;       // Sprint 32.1: wand sparkle animation timer
  uint8_t turn = 0;                    // whose turn it is among the tunes of one feeling
  float slide = 0;  // px/s, downhill
  int pulls = 0;    // of three, to land the fish
  float pull_t = 0, lost = 0;
  Aside aside = Aside::None, last_aside = Aside::None;
  Snap shot = Snap::None;             // take it now
  float shoot = 0, roll = 360;        // until he does; until he wants to
  float near = 0, zoom = 0;          // seconds the picture stays close to him; 0 the island .. 1 twice as big
  float hold_b = -1, print_t = 0;     // B held this long, below 0: not for a picture
  bool cheese = false;                // drawn for a picture
  float aside_t = 0, notice = 20;  // left of it, until the next
  Emote emote = Emote::None;          // over his head
  float emote_t = 0;                  // seconds left of it
  char says[SAYS + 1] = {};
  uint8_t line_of[EVENTS] = {};       // what he said last time
};
void update(Game &g, const Input &in, float dt);
void elapse(Game &g, float seconds, int hour);   // time passed unwatched; hour = now. Wants stop after 48 h, his age does not
void welcome(Game &g, float away, int hour);     // you are back after this many seconds
Want want(const Game &g);
void strike_up(Game &g, const Song *own);  // asked for a tune: he drops what he is at. own: yours
Build build(const Game &g);
bool asking(const Game &g);                      // at sea: which way?
bool yawning(const Game &g, const Input &in);
bool pet_night(int hour);                        // its bedtime
int apple_count(const Game &g);
int home_level(const Game &g);                   // 0..3, better as he grows
constexpr float AIM = .6f;  // B held this long: a picture
constexpr float STUFFED = 30;  // seconds on his bottom after too much food
constexpr float NEAR = 8, ZOOM_TIME = .4f;  // seconds close to him after a touch; from far to near
constexpr float BITE = 20, HAUL = 2.5f, LOST = 2.5f;  // seconds: the fight, the joy, the shame
bool fishing(const Game &g);                     // sits at the pond, line out
int taste(const Game &g, Tool t, int item);      // 1 loves, 0, -1 dislikes
bool has_quirk(const Game &g, Quirk q);
int skill(uint16_t uses);                        // 0..2
int island_level(const Game &g);                 // 0..4, from finds
float liking(const Game &g, Act a);              // 1: as likely as any other
void seed_traits(Game &g);
void stir_rng(Game &g, uint32_t entropy);        // mixes pet id + entropy into g.rng for every random event
int season(int month, bool south);               // 0 winter, 1 spring, 2 summer, 3 autumn
float wind(const Input &in);                     // 0..1
bool call_home(Game &g);                          // back from a trip early; false: he is not on one
bool together(const Game &g);                    // a friend or the partner, free to play
float buddy_x(const Game &g);                    // where that one stands
bool comes_along(const Game &g);
void door_for_friend(Game &g);                  // a friend who is there and up to it
void stand_by(Game &g, float dt);                 // the friend walks up beside him
void share(Game &g);                              // done together: good for both, counted once a visit
int age(const Game &g);                          // 0 small, 1 young, 2 grown
const char *menu_name(const Game &g);
void company(Game &g, float less, float love);  // you did something with him: less lonely, closer to you
Feeling feeling(const Game &g);  // what the menu has picked, nullptr when shut
void render(const Game &g, const Input &in, uint16_t *fb);  // RGB565, W*H

Mood buddy_mood(const Game &g, const Input &in);  // pack.h: how the Claude character feels
