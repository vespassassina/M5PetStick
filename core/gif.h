#pragma once
#include <cstddef>
#include <cstdint>
// A small GIF player: one frame at a time onto a canvas in the screen's own colours.
// The bytes come from a computer over Bluetooth, so nothing in them is trusted.
constexpr int GIF_SIDE = 160;  // wider or taller is refused
struct Gif {
  const uint8_t *data = nullptr;
  size_t len = 0, pos = 0, first = 0;
  int w = 0, h = 0;
  uint16_t bg = 0, global[256] = {};
  // what the frame before asks to be cleared
  int cx = 0, cy = 0, cw = 0, ch = 0;
  uint16_t prefix[4096];
  uint8_t suffix[4096], stack[4096];
  bool open(const uint8_t *p, size_t n, uint16_t back);  // canvas: w * h
  void rewind() { pos = first; cw = ch = 0; }
  // Draws the next frame over the last one; ms: how long it stays. False: no more, or broken.
  bool frame(uint16_t *canvas, int &ms);
};
