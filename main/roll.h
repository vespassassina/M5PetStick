#pragma once
#include "photo.h"
// The film: polaroids in a flash partition of their own. All but roll_list and roll_read belong to the loop.
void roll_init();
int roll_count();
bool roll_put(const uint16_t *pixels, Shot s);    // false: no room, or no film. Written bit by bit by
bool roll_step();                                 // this, once a picture. True: there is more to write
const uint16_t *roll_open(int nth, Shot &s);      // the nth newest, straight from flash; good until the next call
int roll_list(Shot *out);                         // all SHOTS slots, for the page. Their number, or 0
bool roll_read(int slot, int at, void *out, int n);  // the pixels of one
