#include "gif.h"
#include <algorithm>
#include <cstring>
#include "draw.h"

static int word(const uint8_t *p) { return p[0] | p[1] << 8; }
static void palette(uint16_t *to, const uint8_t *p, int n) {
  for (int i = 0; i < n; i++, p += 3) to[i] = draw::C(uint32_t(p[0]) << 16 | p[1] << 8 | p[2]);
}
bool Gif::open(const uint8_t *p, size_t n, uint16_t back) {
  data = p, len = n, bg = back, cw = ch = 0, w = h = 0;
  if (n < 13 || (memcmp(p, "GIF87a", 6) && memcmp(p, "GIF89a", 6))) return false;
  const int wide = word(p + 6), high = word(p + 8);
  if (wide < 1 || high < 1 || wide > GIF_SIDE || high > GIF_SIDE) return false;
  pos = 13;
  memset(global, 0, sizeof global);
  if (p[10] & 0x80) {
    const int colours = 2 << (p[10] & 7);
    if (pos + colours * 3 > n) return false;
    palette(global, p + pos, colours);
    pos += colours * 3;
  }
  w = wide, h = high, first = pos;
  return true;
}
bool Gif::frame(uint16_t *canvas, int &ms) {
  int clear = -1, dispose = 0;  // the transparent colour
  ms = 100;
  // past a chain of blocks; false when it runs off the end
  auto skip = [&] {
    while (pos < len) {
      const int n = data[pos++];
      if (!n) return true;
      pos += n;
    }
    return false;
  };
  if (!w) return false;
  while (pos < len) {
    const int tag = data[pos++];
    if (tag == 0x21) {
      if (pos + 6 < len && data[pos] == 0xF9 && data[pos + 1] == 4) {
        const uint8_t *g = data + pos + 2;
        dispose = g[0] >> 2 & 7;
        ms = std::max(20, word(g + 1) * 10);
        if (word(g + 1) == 0) ms = 100;
        clear = g[0] & 1 ? g[3] : -1;
      }
      pos++;
      if (!skip()) return false;
      continue;
    }
    if (tag != 0x2C || pos + 10 > len) return false;  // the end, or nonsense
    const int x = word(data + pos), y = word(data + pos + 2), fw = word(data + pos + 4), fh = word(data + pos + 6), flags = data[pos + 8];
    pos += 9;
    uint16_t local[256];
    const uint16_t *colour = global;
    if (flags & 0x80) {
      const int colours = 2 << (flags & 7);
      if (pos + colours * 3 > len) return false;
      memset(local, 0, sizeof local);
      palette(local, data + pos, colours);
      pos += colours * 3;
      colour = local;
    }
    if (pos >= len) return false;
    const int bits = data[pos++];
    if (bits < 2 || bits > 8 || fw < 1 || fh < 1 || fw > GIF_SIDE || fh > GIF_SIDE) return false;
    for (int r = cy; r < std::min(h, cy + ch); r++)  // the one before goes
      for (int c = cx; c < std::min(w, cx + cw); c++) canvas[r * w + c] = bg;
    cx = x, cy = y, cw = dispose >= 2 ? fw : 0, ch = dispose >= 2 ? fh : 0;

    const int reset = 1 << bits, stop = reset + 1;
    int width = bits + 1, next = stop + 1, old = -1, head = 0, left = 0;  // left: of this sub-block
    uint32_t hold = 0;
    int held = 0, px = 0, py = 0, pass = 0;
    const bool laced = flags & 0x40;
    static const int START[4] = {0, 4, 2, 1}, STEP[4] = {8, 8, 4, 2};
    bool ended = false;
    auto put = [&](int i) {
      if (py >= fh) return;
      if (i != clear && x + px < w && y + py < h) canvas[(y + py) * w + x + px] = colour[i];
      if (++px < fw) return;
      px = 0;
      if (!laced) { py++; return; }
      py += STEP[pass];
      while (py >= fh && pass < 3) py = START[++pass];
    };
    while (!ended) {
      while (held < width) {
        if (!left) {
          if (pos >= len) return false;
          left = data[pos++];
          if (!left) return py >= fh;  // the blocks end before the end code
        }
        if (pos >= len) return false;
        hold |= uint32_t(data[pos++]) << held;
        held += 8, left--;
      }
      const int code = hold & ((1 << width) - 1);
      hold >>= width, held -= width;
      if (code == reset) { width = bits + 1, next = stop + 1, old = -1; continue; }
      if (code == stop) { ended = true; continue; }
      if (old < 0) {
        if (code >= reset) return false;
        put(code);
        old = head = code;
        continue;
      }
      if (code > next) return false;
      int c = code, depth = 0;
      if (code == next) stack[depth++] = uint8_t(head), c = old;  // the one being made
      while (c > stop && depth < 4095) stack[depth++] = suffix[c], c = prefix[c];
      if (c >= reset) return false;
      head = c;
      put(head);
      while (depth) put(stack[--depth]);
      if (next < 4096) {
        prefix[next] = uint16_t(old), suffix[next] = uint8_t(head);
        if (++next == 1 << width && width < 12) width++;
      }
      old = code;
    }
    pos += left;
    return skip();
  }
  return false;
}
