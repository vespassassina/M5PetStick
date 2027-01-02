#pragma once
#include <cstdint>

// What he plays on his guitar: ringtone text (RTTTL) in, one note at a time out.
constexpr int NOTES = 160, TUNE_TEXT = 512, FREE_TUNES = 3;  // most notes, longest text with its end, tunes he can learn
struct Song {
  int count = 0;
  struct { uint16_t hz, ms; } n[NOTES];  // hz 0: a rest
};
bool read_song(const char *text, Song &out);    // false: not a ringtone, or not 1 to 90 s long; out is then empty
float song_length(const Song &s);               // seconds
int song_at(const Song &s, float t);            // which note, -1: over
int song_hz(const Song &s, float t);            // 0: silence
const Song &free_tune(int i);                   // 0 .. FREE_TUNES - 1, easiest first. All older than copyright
const Song &duet_tune();                        // our own, for two: high notes are the friend's
constexpr int DUET_HZ = 1000;                    // from here up the friend sings
