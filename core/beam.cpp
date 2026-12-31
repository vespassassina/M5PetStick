#include "beam.h"
#include "emote.h"
#include <algorithm>
#include <cstring>

namespace {
uint16_t crc16(const uint8_t *p, size_t n) {
  uint16_t c = 0xFFFF;
  for (size_t i = 0; i < n; i++) {
    c ^= uint16_t(p[i]) << 8;
    for (int b = 0; b < 8; b++) c = (c & 0x8000) ? uint16_t((c << 1) ^ 0x1021) : uint16_t(c << 1);
  }
  return c;
}
void put16(uint8_t *d, uint16_t v) { d[0] = uint8_t(v & 0xFF); d[1] = uint8_t(v >> 8); }
void put32(uint8_t *d, uint32_t v) { for (int i = 0; i < 4; i++) d[i] = uint8_t((v >> (i * 8)) & 0xFF); }
uint16_t get16(const uint8_t *d) { return uint16_t(d[0]) | (uint16_t(d[1]) << 8); }
uint32_t get32(const uint8_t *d) {
  return uint32_t(d[0]) | (uint32_t(d[1]) << 8) | (uint32_t(d[2]) << 16) | (uint32_t(d[3]) << 24);
}
constexpr size_t BEAM_WIRE_LEN = 32;
}  // namespace

size_t beam_encode(const BeamPacket &p, uint8_t out[48]) {
  std::memset(out, 0, BEAM_WIRE_LEN);
  out[0] = 'P'; out[1] = 'B'; out[2] = 1;  // magic + version
  out[3] = uint8_t(p.kind);
  out[4] = p.kin;
  out[5] = p.species;
  out[6] = p.stage;
  out[7] = p.shiny ? 1 : 0;
  put16(out + 8, p.arg);
  put32(out + 10, p.sender_id);
  put32(out + 14, p.nonce);
  for (int i = 0; i < 11 && p.name[i]; i++) out[18 + i] = uint8_t(p.name[i]);
  put16(out + 30, crc16(out, 30));
  return BEAM_WIRE_LEN;
}

bool beam_decode(const uint8_t *in, size_t len, BeamPacket &out) {
  if (!in || len < BEAM_WIRE_LEN) return false;
  if (in[0] != 'P' || in[1] != 'B' || in[2] != 1) return false;
  if (get16(in + 30) != crc16(in, 30)) return false;
  if (in[3] < 1 || in[3] > 4 || in[4] >= SPECIES * COATS) return false;
  out = BeamPacket{};
  out.kind = BeamKind(in[3]);
  out.kin = in[4];
  out.species = in[5] % SPECIES;
  out.stage = std::min<uint8_t>(in[6], Elder);
  out.shiny = in[7] != 0;
  out.arg = get16(in + 8);
  out.sender_id = get32(in + 10);
  out.nonce = get32(in + 14);
  for (int i = 0; i < 11 && in[18 + i] >= 32 && in[18 + i] <= 126; i++) out.name[i] = char(in[18 + i]);
  return true;
}

bool beam_apply(Game &g, BeamGuard &guard, const BeamPacket &p) {
  if (p.sender_id && p.sender_id == g.id) return false;  // ignore own echo
  for (int i = 0; i < 8; i++) {
    if (guard.sender[i] == p.sender_id && guard.nonce[i] == p.nonce) return false;  // replay
  }
  guard.sender[guard.head] = p.sender_id;
  guard.nonce[guard.head] = p.nonce;
  guard.head = (guard.head + 1) & 7;

  switch (p.kind) {
    case BeamKind::Visit:
      g.who = p.kin;
      g.guest = 30.f;
      g.guest_x = std::clamp(g.x + (g.dir >= 0 ? 32.f : -32.f), 60.f, float(WORLD - 60));
      g.heart = 2.f;
      emote(g, Emote::Love, p.name[0] ? p.name : "friend!");
      g.sound = Sound::Hello;
      g.touched = true;
      return true;
    case BeamKind::Gift: {
      const uint16_t gift = std::min<uint16_t>(p.arg ? p.arg : 10, 50);
      g.shop.shells = uint16_t(std::min(9999, int(g.shop.shells) + gift));
      g.shell_pop = 2.f;
      g.heart = 2.f;
      emote(g, Emote::Love, "beam gift!");
      g.sound = Sound::Gift;
      g.touched = true;
      return true;
    }
    case BeamKind::Duel: {
      stir_rng(g, p.sender_id ^ p.nonce);
      const bool won = (g.rng & 1u) != 0;
      g.dance = 3.5f;
      g.shop.shells = uint16_t(std::min(9999, int(g.shop.shells) + (won ? 12 : 6)));
      g.shell_pop = 2.f;
      emote(g, Emote::Wow, won ? "duel won!" : "good duel!");
      g.sound = won ? Sound::Proud : Sound::Happy;
      g.touched = true;
      return true;
    }
    case BeamKind::CoHatch:
      stir_rng(g, p.sender_id ^ p.nonce ^ 0x5A5Au);
      g.heart = 2.5f;
      emote(g, Emote::Star, "egg blessed!");
      g.sound = Sound::Egg;
      g.touched = true;
      return true;
  }
  return false;
}

size_t streetpass_encode(const Game &g, const char *name, uint8_t out[12]) {
  std::memset(out, 0, 12);
  out[0] = 0x53; out[1] = 0x50;  // "SP"
  const uint32_t h = (g.id ? g.id : 1u) * 2654435761u;
  out[2] = uint8_t(h & 0xFF);
  out[3] = uint8_t((h >> 8) & 0xFF);
  out[4] = uint8_t((h >> 16) & 0xFF);
  out[5] = uint8_t((g.species & 7) | ((stage(g) & 7) << 3) | (is_shiny(g.id) ? 0x40 : 0));
  for (int i = 0; i < 5 && name && name[i]; i++) out[6 + i] = uint8_t(name[i]);
  uint8_t sum = 0;
  for (int i = 0; i < 11; i++) sum ^= out[i];
  out[11] = sum;
  return 12;
}

bool streetpass_decode(const uint8_t *in, size_t len, StreetPass &out) {
  if (!in || len < 12 || in[0] != 0x53 || in[1] != 0x50) return false;
  uint8_t sum = 0;
  for (int i = 0; i < 11; i++) sum ^= in[i];
  if (sum != in[11]) return false;
  out = StreetPass{};
  out.id_hash = uint32_t(in[2]) | (uint32_t(in[3]) << 8) | (uint32_t(in[4]) << 16);
  out.species = in[5] & 7;
  out.stage = std::min<uint8_t>((in[5] >> 3) & 7, Elder);
  out.shiny = (in[5] & 0x40) != 0;
  for (int i = 0; i < 5 && in[6 + i] >= 32 && in[6 + i] <= 126; i++) out.name[i] = char(in[6 + i]);
  return true;
}

bool streetpass_seen(Game &g, StreetPassLog &log, const StreetPass &sp, int64_t now_sec) {
  const uint32_t own = ((g.id ? g.id : 1u) * 2654435761u) & 0xFFFFFFu;
  if (sp.id_hash == own) return false;
  for (int i = 0; i < 8; i++) {
    if (log.id_hash[i] == sp.id_hash && (now_sec - log.seen_at[i]) < 21600) return false;
  }
  log.id_hash[log.head] = sp.id_hash;
  log.seen_at[log.head] = now_sec;
  log.head = (log.head + 1) & 7;
  g.shop.shells = uint16_t(std::min(9999, int(g.shop.shells) + 5));
  g.shell_pop = 2.f;
  g.heart = 1.5f;
  emote(g, Emote::Wow, sp.name[0] ? sp.name : "streetpass!");
  g.sound = Sound::Hello;
  g.touched = true;
  return true;
}
