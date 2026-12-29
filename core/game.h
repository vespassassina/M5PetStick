#pragma once
#include <cstdint>
#include "clock.h"
constexpr int W = 240, H = 135, WORLD = 720, MAX_APPLES = 4;
constexpr int ROOM = 480;  // indoors, and where he stands there
constexpr float DOOR = 40, SOFA = 122, FIRE = 196, SHELF = 288, STOVE = 352, BED = 430, HUT = 286;  // HUT: the door from outside
constexpr float DOOR_TIME = .8f;
constexpr float JETTY = 655;  // where the boat waits
constexpr int FINDS = 12, NOWHERE = 4;  // three finds from each of four places: reef, volcano, jungle, ice
constexpr int FIND_AT[FINDS] = {78, 102, 158, 182, 206, 346, 370, 394, 418, 482, 506, 590};  // each has its place on the island
enum class Screen : uint8_t { Eggs, Hatch, Island, Clock, Setup };
enum class Tool : uint8_t { Apple, Hand, Ball };
enum class Go : uint8_t { None, Door, Boat, Dance };  // the bottom button: what you two do
enum class Want : uint8_t { None, Food, Rest, Play, Love };
enum class Sky : uint8_t { Clear, Clouds, Overcast, Fog, Rain, Snow, Storm };
enum class Link : uint8_t { None, Busy, Ok, Bad };  // to your Wi-Fi
enum class Sound : uint8_t { None, Egg, Eat, Happy, No, Hungry, Tired, Bored, Lonely, Chat, Night, Hello, Gift, Dance, Ask, Count };
enum class Keep : uint8_t { Egg, Apple, Ball, Heart, Storm, Snow, Star, Photo };  // on his shelf
struct Input {
  bool a = false, b = false, c = false;  // held; c is the bottom button
  bool shake = false;
  float tilt = 0;             // -1..1, positive = right side down
  int hour = 12;              // local
  Clock now;                  // local
  int battery = 100;          // percent
  int rise = 7 * 60, set = 19 * 60;  // sun, local minutes
  Sky sky = Sky::Clear;
  const uint8_t *qr = nullptr;  // on Screen::Setup: what to scan,
  int code = 0;                 // the password of the stick's own Wi-Fi, 8 digits,
  Link link = Link::None;       // and how it went
};
struct Apple { float x, y; bool on; bool in = false; };  // in: it lies indoors
struct Ball { float x, y, vx, vy, home; bool on, held; };
struct Game {
  Screen screen = Screen::Eggs;
  int species = 0;            // 0 Pip, 1 Ember, 2 Bubble
  float hunger = 65, energy = 10, fun = 40, love = 30;  // wants: 0 content .. 100 badly
  float x = WORLD / 2, goal = WORLD / 2;
  int dir = 1;
  bool front = false;         // faces you
  bool asleep = false, moving = false, nap = false;
  float t = 0, hatch = 0, wait = 0, hold = 0;
  float eat = 0, heart = 0, refuse = 0, smile = 0, greet = 0, sulk = 0, hug = 0, tools = 0;  // seconds left
  float grass = 0;            // 0 short .. 1 long, after a long absence
  bool inside = false;        // at home; x then runs along the room
  bool cross = false;         // on his way to the other side of the door
  bool care = false;          // what he does now is because nobody came
  float door = 0, doing = 0, party = 0, found = 0, talk = 0;  // seconds left
  float chat = 20;            // until he says something
  Want said = Want::None;
  bool goodnight = false;
  double life = 0;            // seconds since he hatched
  uint16_t fed = 0, fetched = 0, petted = 0;
  uint8_t kept = 1;           // a bit for each Keep
  uint8_t seen = 0;           // the home level he has shown you
  Keep gift = Keep::Egg;      // the one just found
  Tool tool = Tool::Apple;
  bool going = false;         // the row on show is the bottom button's
  Go pick = Go::Door, errand = Go::None;  // chosen in it, and what he is on his way to do
  float dance = 0, fade = 0;  // seconds left
  float trip = 0, span = 0;   // seconds until he is back from sea, 0 at home; and of the whole trip
  uint8_t way[2] = {0, 1};    // the places he can choose from: top button, bottom button
  uint8_t place = NOWHERE;    // where he is sailing, or was last
  bool early = false;         // called back
  uint16_t finds = 0;         // a bit for each
  uint8_t card = 0;           // the postcard to show: find + 1
  bool wasA = false, wasB = false, wasC = false;
  uint32_t rng = 12345;
  Apple apples[MAX_APPLES] = {};
  Ball ball = {};
  Clock clock;                // being set, on Screen::Clock
  int field = 0;              // hour, minute, day, month, year
  // For the device to read and clear
  bool touched = false;       // something worth saving happened
  bool clock_set = false;
  Sound sound = Sound::None;
};
void update(Game &g, const Input &in, float dt);
void elapse(Game &g, float seconds, int hour);   // time passed unwatched; hour = now. Wants stop after 48 h, his age does not
void welcome(Game &g, float away, int hour);     // you are back after this many seconds
Want want(const Game &g);
bool asking(const Game &g);                      // at sea: which way?
bool yawning(const Game &g, const Input &in);
bool pet_night(int hour);                        // its bedtime
int apple_count(const Game &g);
int home_level(const Game &g);                   // 0..3, better as he grows
int age(const Game &g);                          // 0 baby, 1 young, 2 grown
void render(const Game &g, const Input &in, uint16_t *fb);  // RGB565, W*H
