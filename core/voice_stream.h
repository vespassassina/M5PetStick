#pragma once
#include <cstddef>
#include <cstdint>

// Sprint 35: 4:1 IMA-ADPCM voice codec (8 kHz -> 4 KB/s) + WebSocket JSON voice frame builder.
struct AdpcmState {
  int16_t pred = 0;
  int8_t index = 0;
};

size_t adpcm_encode(AdpcmState &s, const int16_t *pcm, int count, uint8_t *out, size_t cap);
int adpcm_decode(AdpcmState &s, const uint8_t *in, size_t len, int16_t *pcm, int max_samples);
int voice_frame_json(const uint8_t *adpcm, size_t len, int rate_hz, char *out, size_t cap);
