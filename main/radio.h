#pragma once
#include <cstdint>
#include "../core/beam.h"

// Sprint 34: Live ESP-NOW Stick-to-Stick Beam + Passive Wi-Fi Travel Radar
void radio_espnow_init();
bool radio_beam_send(const BeamPacket &p);
bool radio_beam_poll(BeamPacket &out);
int radio_radar_scan(uint32_t *out_hashes, int max_count);
