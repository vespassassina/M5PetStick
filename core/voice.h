#pragma once
#include "game.h"
float voice_length(Sound s);                                  // seconds, 0 for None
int voice(Sound s, int species, uint32_t seed, float t, uint32_t own = 0);  // Hz at t; 0 = a rest, or over; own: Gene::Voice

// Animalese: speaks a short text phrase in character syllables tuned to species, stage, Gene::Voice, and mood (-1..+1).
float animalese_length(const char *text);
int animalese(const char *text, int species, int stage, uint32_t own, float t, int mood = 0);
