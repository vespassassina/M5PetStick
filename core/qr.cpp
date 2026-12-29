#include "qr.h"
#include <cstdlib>
#include <cstring>
#include <initializer_list>

static uint8_t mul(uint8_t a, uint8_t b) {  // in GF(256), polynomial 0x11D
  int r = 0;
  for (int i = 7; i >= 0; i--) r = (r << 1) ^ ((r >> 7) * 0x11D) ^ ((b >> i & 1) * a);
  return uint8_t(r);
}

bool qr(const char *text, uint8_t *m) {
  constexpr int DATA = 55, EC = 15;
  const size_t len = strlen(text);
  if (len > DATA - 2) return false;
  uint8_t c[DATA + EC] = {};
  c[0] = uint8_t(0x40 | len >> 4);  // byte mode, then the length: everything sits half a byte off
  c[1] = uint8_t(len << 4);
  for (size_t i = 0; i < len; i++) {
    c[i + 1] |= uint8_t(text[i]) >> 4;
    c[i + 2] = uint8_t(text[i] << 4);
  }
  for (size_t i = len + 2, k = 0; i < DATA; i++, k++) c[i] = k % 2 ? 0x11 : 0xEC;
  // Reed-Solomon
  uint8_t gen[EC] = {}, root = 1;
  gen[EC - 1] = 1;
  for (int i = 0; i < EC; i++, root = mul(root, 2))
    for (int j = 0; j < EC; j++) gen[j] = mul(gen[j], root) ^ (j + 1 < EC ? gen[j + 1] : 0);
  uint8_t *ec = c + DATA;
  for (int i = 0; i < DATA; i++) {
    const uint8_t f = c[i] ^ ec[0];
    memmove(ec, ec + 1, EC - 1);
    ec[EC - 1] = 0;
    for (int j = 0; j < EC; j++) ec[j] ^= mul(gen[j], f);
  }
  // Fixed parts: 2 = not set yet
  memset(m, 2, QR * QR);
  auto set = [&](int x, int y, int dark) { if (x >= 0 && y >= 0 && x < QR && y < QR) m[y * QR + x] = uint8_t(dark); };
  for (int i = 0; i < QR; i++) { set(6, i, i % 2 == 0); set(i, 6, i % 2 == 0); }
  auto ring = [](int dx, int dy) { return abs(dx) > abs(dy) ? abs(dx) : abs(dy); };
  const int eyes[3][2] = {{3, 3}, {QR - 4, 3}, {3, QR - 4}};
  for (auto &e : eyes)
    for (int dy = -4; dy <= 4; dy++)
      for (int dx = -4; dx <= 4; dx++) set(e[0] + dx, e[1] + dy, ring(dx, dy) != 2 && ring(dx, dy) != 4);
  for (int dy = -2; dy <= 2; dy++)
    for (int dx = -2; dx <= 2; dx++) set(22 + dx, 22 + dy, ring(dx, dy) != 1);
  const int fmt = 0x77C4;  // level L, mask 0
  auto bit = [&](int i) { return fmt >> i & 1; };
  for (int i = 0; i < 6; i++) { set(8, i, bit(i)); set(14 - i - 9, 8, bit(i + 9)); }
  set(8, 7, bit(6)); set(8, 8, bit(7)); set(7, 8, bit(8));
  for (int i = 0; i < 8; i++) set(QR - 1 - i, 8, bit(i));
  for (int i = 8; i < 15; i++) set(8, QR - 15 + i, bit(i));
  set(8, QR - 8, 1);
  // Data, two columns at a time, up and down
  int n = 0;
  for (int right = QR - 1; right > 0; right -= 2) {
    if (right == 6) right = 5;
    for (int v = 0; v < QR; v++) {
      const int y = (right + 1) & 2 ? v : QR - 1 - v;
      for (int x : {right, right - 1}) {
        if (m[y * QR + x] != 2) continue;
        const int b = n < (DATA + EC) * 8 ? c[n / 8] >> (7 - n % 8) & 1 : 0;
        n++;
        m[y * QR + x] = uint8_t(b ^ ((x + y) % 2 == 0));
      }
    }
  }
  return true;
}
