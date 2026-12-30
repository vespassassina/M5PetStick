#pragma once
#include "game.h"
// What he shows above his head: a small picture and up to 16 letters.
enum class Event : uint8_t { Petted, Food, Toy, Fetched, Fed, Snack, Stuffed, Refused, Shaken, Bumped, LostFish, Hello, Loved, Yuck, Meh, Grump, Count };
void emote(Game &g, Emote e, const char *text);  // the one way in, also for a brain later: anything that can not be drawn is dropped
void react(Game &g, Event e);                    // his own choice for this, never the same twice running
bool idle(const Game &g);                        // hands free: he can turn to you
