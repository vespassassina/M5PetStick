#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "gif.h"
// The character the Claude app sends: a folder of GIFs (or words) and a manifest, kept in its own flash.
struct Flash {
  virtual ~Flash() = default;  // the room it lives in
  virtual uint32_t size() const = 0;
  virtual bool erase(uint32_t at) = 0;  // one sector
  virtual bool write(uint32_t at, const void *p, uint32_t n) = 0;
  virtual bool read(uint32_t at, void *p, uint32_t n) = 0;
};
constexpr uint32_t SECTOR = 4096;
constexpr uint32_t PACK_MOST = 1800 * 1024;  // of a folder
constexpr int PACK_FILES = 33;               // the manifest and 32 GIFs
struct PackFile { char name[32]; uint32_t at, size; };
struct PackDir { uint32_t magic, count; char name[32]; PackFile file[PACK_FILES]; };

enum class Mood : uint8_t { Sleep, Idle, Busy, Attention, Celebrate, Dizzy, Heart, Count };
constexpr int MOODS = int(Mood::Count), TURNS = 16, WORDS = 8;
struct Character {
  char name[32];
  bool text;
  uint16_t body, bg, fg, dim;
  int delay;                  // of a word frame, ms
  uint8_t n[MOODS];           // of files, or words
  uint8_t file[MOODS][TURNS];
  char words[MOODS][WORDS][20];
};
// The manifest against the files that came. False: nothing to show in it.
bool character_read(const char *json, size_t len, const PackDir &dir, Character &c);

class Pack {
 public:
  explicit Pack(Flash &f) : flash(f) {}
  // One line from the computer. Returns the length of the answer in out, 0: the line was not for the folder.
  int line(const char *p, size_t n, char *out, size_t cap);
  bool load(PackDir &d) const;        // false: none whole
  void stop();                        // the computer left
  std::atomic<uint32_t> turn{0};      // another one, or none: look again
  std::atomic<int> coming{-1};        // percent of one on its way, below 0: none
 private:
  Flash &flash;
  PackDir dir = {};
  bool taking = false, open = false;
  uint32_t total = 0, had = 0, got = 0, at = 0, clean = 0;
  char data[1400];  // one writer: the Bluetooth task
  uint8_t raw[1024];
};

struct PackFace {  // what to draw of it
  const uint16_t *px = nullptr;  // w * h
  int w = 0, h = 0;
  const char *words = nullptr;
  uint16_t body = 0, bg = 0, fg = 0, dim = 0;
  int coming = -1;               // percent of one on its way
};
class Player {
 public:
  Player(Flash &f, const Pack &p) : flash(f), pack(p) {}
  const PackFace &tick(Mood m, float dt);
 private:
  void look(), start();
  Flash &flash;
  const Pack &pack;
  uint32_t seen = ~0u;
  bool there = false;
  PackDir dir = {};
  Character ch = {};
  PackFace face;
  Gif gif;
  std::vector<uint8_t> bytes;
  std::vector<uint16_t> canvas;
  Mood mood = Mood::Count;
  int at = 0;                  // of the mood's files
  float shown = 0, wait = 0;   // seconds on this file, and left of this frame
};
