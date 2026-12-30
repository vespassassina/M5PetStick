#pragma once
#include "game.h"
#include "voice.h"
// What game.cpp lends to life.cpp.
namespace inner {
void teach(Game &g, int loved);
void older(Game &g, double was);
float rnd(Game &g);  // 0..1
void add(float &want, float v);
void say(Game &g, Sound s);
void note(Game &g, Moment m);
void put(Game &g, bool inside, float x);
bool walk(Game &g, float to, float speed, float dt);
Apple *drop(Game &g, float x, float y);
float beside(const Game &g, float x);
bool reach(Game &g, bool inside, float x, float speed, float dt);
}
