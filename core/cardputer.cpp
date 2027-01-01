#include "cardputer.h"
#include "emote.h"
#include "voice.h"
#include <algorithm>
#include <cmath>
#include <cstring>

bool map_key_shortcut(char key, Input &in) {
  const char k = (key >= 'A' && key <= 'Z') ? char(key + 32) : key;
  switch (k) {
    case '\r': case '\n': in.a = true; return true;
    case '\t': case 27: in.b = true; return true;
    case 'a': in.tilt = -0.8f; return true;
    case 'd': in.tilt = 0.8f; return true;
    case ' ': in.a = true; in.b = true; return true;  // Push-to-Talk hold
    case 'f': case 'p': case 'h': case 't': case 'c': return true;
    default: return false;
  }
}

void chat_type(PetChat &c, char ch) {
  if (ch == '\b' || ch == 127) {
    if (c.len > 0) c.buf[--c.len] = 0;
    return;
  }
  if (ch >= 32 && ch <= 126 && c.len < int(sizeof(c.buf)) - 1) {
    c.buf[c.len++] = ch;
    c.buf[c.len] = 0;
  }
}

static bool has_word(const char *hay, const char *needle) {
  const size_t nlen = std::strlen(needle);
  for (const char *p = hay; *p; p++) {
    size_t i = 0;
    for (; i < nlen && p[i]; i++) {
      const char a = (p[i] >= 'A' && p[i] <= 'Z') ? char(p[i] + 32) : p[i];
      if (a != needle[i]) break;
    }
    if (i == nlen) return true;
  }
  return false;
}

bool chat_submit(Game &g, PetChat &c, char *reply, size_t reply_cap) {
  if (c.len <= 0 || !reply || reply_cap < 8) return false;
  const char *ans = "haha tell me more!";
  Emote em = Emote::Star;
  if (has_word(c.buf, "love") || has_word(c.buf, "good")) {
    ans = "best human ever!";
    em = Emote::Love;
    g.heart = 2.f;
    g.love = std::max(0.f, g.love - 15.f);
  } else if (has_word(c.buf, "food") || has_word(c.buf, "hungry") || has_word(c.buf, "eat")) {
    ans = "snack time!";
    em = Emote::Wow;
  } else if (has_word(c.buf, "dance") || has_word(c.buf, "music")) {
    ans = "let's dance!";
    em = Emote::Music;
    g.dance = 3.f;
  } else if (has_word(c.buf, "sleep") || has_word(c.buf, "night")) {
    ans = "sweet dreams!";
    em = Emote::Love;
  }
  std::strncpy(reply, ans, reply_cap - 1);
  reply[reply_cap - 1] = 0;
  emote(g, em, ans);
  c.len = 0;
  c.buf[0] = 0;
  return true;
}

void typing_start(TypingGame &t, uint32_t seed) {
  static constexpr const char *WORDS[] = {"quantum", "website", "pixel", "rocket", "guitar", "island", "robot", "coffee"};
  t = TypingGame{};
  t.active = true;
  std::strncpy(t.target, WORDS[seed % 8], sizeof(t.target) - 1);
}

void typing_key(Game &g, TypingGame &t, char ch) {
  if (!t.active) return;
  const char k = (ch >= 'A' && ch <= 'Z') ? char(ch + 32) : ch;
  if (k == t.target[t.pos]) {
    t.pos++;
    if (t.target[t.pos] == 0) {
      t.active = false;
      t.won = true;
      g.shop.shells = uint16_t(std::min(9999, int(g.shop.shells) + 15));
      g.shell_pop = 2.f;
      g.fun = std::max(0.f, g.fun - 20.f);
      emote(g, Emote::Star, "coded it!");
      g.sound = Sound::Proud;
      g.touched = true;
    }
  } else {
    t.mistakes++;
  }
}

void pcm_render_animalese(const char *text, int species, int stage, uint32_t own, int sample_rate, int16_t *out, int count, float start_t) {
  if (!out || count <= 0 || sample_rate <= 0) return;
  float phase = 0.f;
  const float dt = 1.f / float(sample_rate);
  for (int i = 0; i < count; i++) {
    const int hz = animalese(text, species, stage, own, start_t + float(i) * dt, 0);
    if (hz <= 0) {
      out[i] = 0;
      continue;
    }
    phase += 6.2831853f * float(hz) * dt;
    if (phase > 6.2831853f) phase -= 6.2831853f;
    // Warm fundamental + soft 2nd harmonic formant blend for ES8311 speaker
    const float sample = 0.72f * std::sin(phase) + 0.28f * std::sin(phase * 2.f);
    out[i] = int16_t(std::clamp(int(sample * 14000.f), -30000, 30000));
  }
}

bool parse_mod_pack(const char *json, size_t len, ModPack &out) {
  out = ModPack{};
  if (!json || len == 0 || len > 2048) return false;
  auto find_key = [&](const char *k) -> const char * {
    const size_t kl = std::strlen(k);
    for (size_t i = 0; i + kl + 3 < len; i++) {
      if (json[i] == '"' && std::memcmp(json + i + 1, k, kl) == 0 && json[i + 1 + kl] == '"') {
        const char *p = json + i + 2 + kl;
        while (p < json + len && (*p == ' ' || *p == ':')) p++;
        return p;
      }
    }
    return nullptr;
  };
  const char *tp = find_key("title");
  if (!tp || *tp != '"') return false;
  tp++;
  int n = 0;
  while (tp < json + len && *tp != '"' && n < int(sizeof(out.title)) - 1) {
    if (*tp >= 32 && *tp <= 126) out.title[n++] = *tp;
    tp++;
  }
  out.title[n] = 0;
  if (n == 0) return false;
  if (const char *ap = find_key("accent")) {
    unsigned long v = 0;
    while (ap < json + len && *ap >= '0' && *ap <= '9') { v = v * 10 + unsigned(*ap - '0'); ap++; }
    out.accent_rgb565 = uint16_t(v & 0xFFFFu);
  }
  if (const char *sp = find_key("shells")) {
    unsigned long v = 0;
    while (sp < json + len && *sp >= '0' && *sp <= '9') { v = v * 10 + unsigned(*sp - '0'); sp++; }
    out.bonus_shells = uint8_t(std::min<unsigned long>(v, 50));
  }
  out.valid = true;
  return true;
}

namespace {
uint32_t crc32_calc(const uint8_t *data, size_t len) {
  uint32_t c = 0xFFFFFFFFu;
  for (size_t i = 0; i < len; i++) {
    c ^= data[i];
    for (int b = 0; b < 8; b++) c = (c & 1u) ? ((c >> 1) ^ 0xEDB88320u) : (c >> 1);
  }
  return ~c;
}
void put32(uint8_t *d, uint32_t v) { for (int i = 0; i < 4; i++) d[i] = uint8_t((v >> (i * 8)) & 0xFF); }
uint32_t get32(const uint8_t *d) {
  return uint32_t(d[0]) | (uint32_t(d[1]) << 8) | (uint32_t(d[2]) << 16) | (uint32_t(d[3]) << 24);
}
}  // namespace

void transfer_tx_init(TransferTx &tx, const uint8_t *save, size_t len, uint32_t token) {
  tx = TransferTx{};
  tx.len = std::min<size_t>(len, SAVE_SIZE);
  std::memcpy(tx.data, save, tx.len);
  tx.token = token;
  tx.crc32 = crc32_calc(tx.data, tx.len);
  tx.total = int((tx.len + TRANSFER_CHUNK_BYTES - 1) / TRANSFER_CHUNK_BYTES);
}

size_t transfer_tx_chunk(const TransferTx &tx, int idx, uint8_t out[80]) {
  if (idx < 0 || idx >= tx.total) return 0;
  const size_t off = size_t(idx) * TRANSFER_CHUNK_BYTES;
  const size_t n = std::min<size_t>(TRANSFER_CHUNK_BYTES, tx.len - off);
  out[0] = 'P'; out[1] = 'T';  // Pet Transfer magic
  out[2] = uint8_t(idx);
  out[3] = uint8_t(tx.total);
  put32(out + 4, tx.token);
  put32(out + 8, tx.crc32);
  out[12] = uint8_t(n);
  out[13] = uint8_t(tx.len & 0xFF);
  out[14] = uint8_t((tx.len >> 8) & 0xFF);
  std::memcpy(out + 15, tx.data + off, n);
  return 15 + n;
}

void transfer_rx_init(TransferRx &rx) { rx = TransferRx{}; }

bool transfer_rx_chunk(TransferRx &rx, const uint8_t *pkt, size_t len) {
  if (!pkt || len < 16 || pkt[0] != 'P' || pkt[1] != 'T') return false;
  const int idx = pkt[2], total = pkt[3];
  if (total <= 0 || total > TRANSFER_MAX_CHUNKS || idx >= total) return false;
  const uint32_t tok = get32(pkt + 4), crc = get32(pkt + 8);
  const size_t n = pkt[12];
  const size_t total_len = size_t(pkt[13]) | (size_t(pkt[14]) << 8);
  if (n == 0 || n > TRANSFER_CHUNK_BYTES || len < 15 + n || total_len > SAVE_SIZE) return false;
  if (rx.token == 0) {
    rx.token = tok;
    rx.expected_crc = crc;
    rx.total = total;
    rx.total_len = total_len;
  } else if (rx.token != tok || rx.expected_crc != crc || rx.total != total) {
    return false;
  }
  const size_t off = size_t(idx) * TRANSFER_CHUNK_BYTES;
  if (off + n > SAVE_SIZE) return false;
  std::memcpy(rx.data + off, pkt + 15, n);
  rx.seen_mask |= (1u << idx);
  return true;
}

bool transfer_rx_finish(const TransferRx &rx, uint8_t *out_save, size_t cap, uint32_t &ack_token) {
  if (rx.total <= 0 || rx.total_len == 0 || rx.total_len > cap) return false;
  const uint32_t full_mask = (1u << rx.total) - 1u;
  if ((rx.seen_mask & full_mask) != full_mask) return false;
  if (crc32_calc(rx.data, rx.total_len) != rx.expected_crc) return false;
  std::memcpy(out_save, rx.data, rx.total_len);
  ack_token = rx.token;
  return true;
}

// The TCA8418 counts on a 7 x 8 matrix, ten to a row, from one; bit 7 is "pressed".
// M5's wiring folds that into the 4 x 14 keys as printed on the board.
void key_event(Keys &k, uint8_t raw) {
  const int n = (raw & 0x7F) - 1;
  if (n < 0 || n >= 80) return;
  const int row = n / 10, col = n % 10;
  const int x = row * 2 + (col > 3), y = col % 4;
  if (x >= 14) return;
  const uint64_t bit = 1ULL << (y * 14 + x);
  if (raw & 0x80) k.down |= bit;
  else k.down &= ~bit;
}

uint8_t key_buttons(const Keys &k) {
  static const struct { uint8_t x, y, does; } map[] = {
      {13, 2, KEY_A},                                       // Enter
      {0, 1, KEY_B},    {11, 3, KEY_B},                     // Tab, '.'
      {0, 0, KEY_C},    {13, 0, KEY_C},                     // '`' (Esc), Backspace
      {13, 3, KEY_A | KEY_B},                               // Space
      {10, 3, KEY_LEFT}, {2, 2, KEY_LEFT},                  // ',' and 'a'
      {12, 3, KEY_RIGHT}, {4, 2, KEY_RIGHT},                // '/' and 'd'
  };
  uint8_t out = 0;
  for (const auto &m : map)
    if (k.down >> (m.y * 14 + m.x) & 1) out |= m.does;
  return out;
}
