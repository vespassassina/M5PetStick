#pragma once
#include <cstddef>
#include <cstdint>
#include "game.h"

// Sprint 31.1: Offline ESP-NOW Stick-to-Stick Beam (Visit, Gift, Duel, CoHatch)
enum class BeamKind : uint8_t { Visit = 1, Gift = 2, Duel = 3, CoHatch = 4 };

struct BeamPacket {
  BeamKind kind = BeamKind::Visit;
  uint8_t kin = 0;
  uint8_t species = 0;
  uint8_t stage = 0;
  bool shiny = false;
  uint16_t arg = 0;  // shells / gift id / duel move
  uint32_t sender_id = 0;
  uint32_t nonce = 0;
  char name[12] = {};
};

struct BeamGuard {
  uint32_t sender[8] = {};
  uint32_t nonce[8] = {};
  int head = 0;
};

size_t beam_encode(const BeamPacket &p, uint8_t out[48]);
bool beam_decode(const uint8_t *in, size_t len, BeamPacket &out);
bool beam_apply(Game &g, BeamGuard &guard, const BeamPacket &p);

// Sprint 31.2: BLE StreetPass Beacon (12-byte manufacturer advertisement)
struct StreetPass {
  uint32_t id_hash = 0;
  uint8_t species = 0;
  uint8_t stage = 0;
  bool shiny = false;
  char name[6] = {};
};

struct StreetPassLog {
  uint32_t id_hash[8] = {};
  int64_t seen_at[8] = {};
  int head = 0;
};

size_t streetpass_encode(const Game &g, const char *name, uint8_t out[12]);
bool streetpass_decode(const uint8_t *in, size_t len, StreetPass &out);
bool streetpass_seen(Game &g, StreetPassLog &log, const StreetPass &sp, int64_t now_sec);
