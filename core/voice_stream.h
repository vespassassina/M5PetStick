#pragma once
#include <cstddef>
#include <cstdint>

// What you say to him: 4:1 IMA-ADPCM (16 kHz -> 8 KB/s), sent to the Hub in binary pieces.
constexpr int VOICE_RATE = 16000;
constexpr size_t VOICE_MOST = 5 * VOICE_RATE / 2;  // five seconds
struct AdpcmState {
  int16_t pred = 0;
  int8_t index = 0;
};

size_t adpcm_encode(AdpcmState &s, const int16_t *pcm, int count, uint8_t *out, size_t cap);
int adpcm_decode(AdpcmState &s, const uint8_t *in, size_t len, int16_t *pcm, int max_samples);
// The next piece from `off`: 'V', flags (1 the first, 2 the last), sound. 0 when all is sent.
size_t voice_piece(const uint8_t *adpcm, size_t len, size_t &off, uint8_t *out, size_t cap);
