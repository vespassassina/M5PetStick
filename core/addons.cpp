#include "addons.h"
#include "emote.h"
#include <algorithm>

uint32_t nec_frame(uint8_t addr, uint8_t cmd) {
  return uint32_t(addr) | (uint32_t(uint8_t(~addr)) << 8) | (uint32_t(cmd) << 16) | (uint32_t(uint8_t(~cmd)) << 24);
}

void trigger_wand(Game &g) {
  g.ir_fire = true;
  g.wand_t = 1.8f;
  g.fun = std::max(0.f, g.fun - 12.f);
  emote(g, Emote::Star, "zap!");
  g.sound = Sound::Gift;
}

RoomFeel apply_env(Game &g, const EnvReading &e, float prev_hpa) {
  if (!e.valid) return RoomFeel::Cozy;
  if (prev_hpa > 0.f && (prev_hpa - e.hpa) >= 3.f) {
    emote(g, Emote::Wow, "storm coming!");
    return RoomFeel::StormComing;
  }
  if (e.temp_c < 17.f) {
    emote(g, Emote::Sweat, "brrr chilly!");
    return RoomFeel::Chilly;
  }
  if (e.temp_c > 28.f) {
    emote(g, Emote::Sweat, "so warm!");
    return RoomFeel::Hot;
  }
  return RoomFeel::Cozy;
}

NfcGift apply_nfc_tap(Game &g, NfcLog &log, const uint8_t *uid, int uid_len, uint16_t day_key) {
  if (!uid || uid_len <= 0 || uid_len > 16) return NfcGift::None;
  uint32_t h = 2166136261u;
  for (int i = 0; i < uid_len; i++) {
    h ^= uid[i];
    h *= 16777619u;
  }
  if (!h) h = 1u;
  for (int i = 0; i < 16; i++) {
    if (log.uid_hash[i] == h && log.day[i] == day_key) return NfcGift::None;  // 1 tap per card per day
  }
  log.uid_hash[log.head] = h;
  log.day[log.head] = day_key;
  log.head = (log.head + 1) & 15;

  const NfcGift gift = NfcGift(1 + (h % 4));
  switch (gift) {
    case NfcGift::RareFood:
      g.hunger = std::max(0.f, g.hunger - 35.f);
      g.love = std::max(0.f, g.love - 15.f);
      emote(g, Emote::Love, "rare treat!");
      break;
    case NfcGift::SecretHat:
      g.shop.shells = uint16_t(std::min(9999, int(g.shop.shells) + 20));
      g.shell_pop = 2.f;
      emote(g, Emote::Star, "secret hat!");
      break;
    case NfcGift::MysteryTicket:
      g.shop.shells = uint16_t(std::min(9999, int(g.shop.shells) + 25));
      g.shell_pop = 2.f;
      emote(g, Emote::Wow, "flight ticket!");
      break;
    case NfcGift::Shells:
      g.shop.shells = uint16_t(std::min(9999, int(g.shop.shells) + 15));
      g.shell_pop = 2.f;
      emote(g, Emote::Star, "bonus shells!");
      break;
    case NfcGift::None:
      return NfcGift::None;
  }
  g.heart = 2.f;
  g.sound = Sound::Gift;
  g.touched = true;
  return gift;
}
