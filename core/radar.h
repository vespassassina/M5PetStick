#pragma once
#include <cstdint>
#include "game.h"

// Sprint 31.3: Privacy-safe Pocket Travel Radar (stores 32-bit FNV-1a BSSID hashes only, never SSIDs or raw MACs).
struct TravelRadar {
  uint32_t seen[64] = {};
  int head = 0;
  int64_t last_find = 0;
  uint16_t day_key = 0;
  uint8_t day_count = 0;
  uint16_t places_found = 0;
};

uint32_t bssid_hash(const uint8_t mac[6]);
bool radar_scan(Game &g, TravelRadar &r, const uint32_t *hashes, int count, int64_t now_sec, uint16_t day_key);
