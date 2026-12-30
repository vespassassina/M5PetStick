#pragma once
#include <cstdint>
#include "game.h"
#include "web.h"
// The weather and the time where the pet is, now. No device code here.
struct Air { Report r; int64_t at = 0; };  // what the service said, and when by the chip; 0: nothing yet
int city_of(const Game &g);                          // the town he visits, 0 .. 7; -1: he is not in one
void city_where(int city, float &lat, float &lon);
// home is the weather at the settings' place, town the weather at town number town_is.
Outside outside(const Game &g, const Settings &s, const Input &in, const Air &home, const Air &town, int town_is, int64_t rtc);
