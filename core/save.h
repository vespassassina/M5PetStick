#pragma once
#include <cstddef>
#include "game.h"
constexpr size_t SAVE_SIZE = 824;
void pack(const Game &g, int64_t when, uint8_t out[SAVE_SIZE]);
bool unpack(const uint8_t *in, size_t len, Game &g, int64_t &when);  // reads versions 1 to 15
