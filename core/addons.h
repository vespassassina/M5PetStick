#pragma once
#include <cstdint>
#include "game.h"

// Sprint 32.1: IR Magic Wand / Mischievous Prank (NEC 38 kHz frame)
uint32_t nec_frame(uint8_t addr, uint8_t cmd);
void trigger_wand(Game &g);

// Sprint 32.2: Plug-and-play Grove ENV III/IV (temp/humidity/pressure)
struct EnvReading {
  float temp_c = 22.f;
  float hum_pct = 50.f;
  float hpa = 1013.f;
  bool valid = false;
};
enum class RoomFeel : uint8_t { Cozy, Chilly, Hot, StormComing };
RoomFeel apply_env(Game &g, const EnvReading &e, float prev_hpa);

// Sprint 32.2: Plug-and-play Grove RFID/NFC Amiibo-style cards
enum class NfcGift : uint8_t { None, RareFood, SecretHat, MysteryTicket, Shells };
struct NfcLog {
  uint32_t uid_hash[16] = {};
  uint16_t day[16] = {};
  int head = 0;
};
NfcGift apply_nfc_tap(Game &g, NfcLog &log, const uint8_t *uid, int uid_len, uint16_t day_key);
