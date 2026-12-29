#pragma once
#include "game.h"
float voice_length(Sound s);                                  // seconds, 0 for None
int voice(Sound s, int species, uint32_t seed, float t);      // Hz at t seconds in; 0 = a rest, or over
