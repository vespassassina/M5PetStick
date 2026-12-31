#include "voice_stream.h"
#include <algorithm>
#include <cstdio>

namespace {
constexpr int8_t INDEX_TAB[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};
constexpr int16_t STEP_TAB[89] = {
    7,     8,     9,     10,    11,    12,    13,    14,    16,    17,    19,    21,    23,    25,    28,
    31,    34,    37,    41,    45,    50,    55,    60,    66,    73,    80,    88,    97,    107,   118,
    130,   143,   157,   173,   190,   209,   230,   253,   279,   307,   337,   371,   408,   449,   494,
    544,   598,   658,   724,   796,   876,   963,   1060,  1166,  1282,  1411,  1552,  1707,  1878,  2066,
    2272,  2499,  2749,  3024,  3327,  3660,  4026,  4428,  4871,  5358,  5894,  6484,  7132,  7845,  8630,
    9493,  10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};

uint8_t enc_nibble(AdpcmState &s, int16_t sample) {
  int step = STEP_TAB[s.index];
  int diff = int(sample) - int(s.pred);
  uint8_t code = 0;
  if (diff < 0) { code = 8; diff = -diff; }
  int vpdiff = step >> 3;
  if (diff >= step) { code |= 4; diff -= step; vpdiff += step; }
  if (diff >= (step >> 1)) { code |= 2; diff -= (step >> 1); vpdiff += (step >> 1); }
  if (diff >= (step >> 2)) { code |= 1; vpdiff += (step >> 2); }
  int pred = int(s.pred) + ((code & 8) ? -vpdiff : vpdiff);
  s.pred = int16_t(std::clamp(pred, -32768, 32767));
  s.index = int8_t(std::clamp(int(s.index) + int(INDEX_TAB[code]), 0, 88));
  return code;
}

int16_t dec_nibble(AdpcmState &s, uint8_t code) {
  int step = STEP_TAB[s.index];
  int vpdiff = step >> 3;
  if (code & 4) vpdiff += step;
  if (code & 2) vpdiff += step >> 1;
  if (code & 1) vpdiff += step >> 2;
  int pred = int(s.pred) + ((code & 8) ? -vpdiff : vpdiff);
  s.pred = int16_t(std::clamp(pred, -32768, 32767));
  s.index = int8_t(std::clamp(int(s.index) + int(INDEX_TAB[code & 15]), 0, 88));
  return s.pred;
}
}  // namespace

size_t adpcm_encode(AdpcmState &s, const int16_t *pcm, int count, uint8_t *out, size_t cap) {
  if (!pcm || !out || count <= 0) return 0;
  size_t w = 0;
  for (int i = 0; i < count && w < cap; i += 2) {
    const uint8_t lo = enc_nibble(s, pcm[i]);
    const uint8_t hi = (i + 1 < count) ? enc_nibble(s, pcm[i + 1]) : 0;
    out[w++] = uint8_t((lo & 0x0F) | ((hi & 0x0F) << 4));
  }
  return w;
}

int adpcm_decode(AdpcmState &s, const uint8_t *in, size_t len, int16_t *pcm, int max_samples) {
  if (!in || !pcm || len == 0 || max_samples <= 0) return 0;
  int w = 0;
  for (size_t i = 0; i < len && w < max_samples; i++) {
    pcm[w++] = dec_nibble(s, in[i] & 0x0F);
    if (w < max_samples) pcm[w++] = dec_nibble(s, (in[i] >> 4) & 0x0F);
  }
  return w;
}

int voice_frame_json(const uint8_t *adpcm, size_t len, int rate_hz, char *out, size_t cap) {
  if (!adpcm || !out || len == 0 || len > 8192) return 0;
  const size_t need = 44 + len * 2;
  if (cap < need) return 0;
  int n = std::snprintf(out, cap, "{\"type\":\"voice\",\"rate\":%d,\"hex\":\"", rate_hz);
  if (n <= 0 || size_t(n) + len * 2 + 3 >= cap) return 0;
  static constexpr char HEX[] = "0123456789abcdef";
  for (size_t i = 0; i < len; i++) {
    out[n++] = HEX[(adpcm[i] >> 4) & 0x0F];
    out[n++] = HEX[adpcm[i] & 0x0F];
  }
  out[n++] = '"';
  out[n++] = '}';
  out[n] = 0;
  return n;
}
