#include "radar.h"
#include "emote.h"
#include <algorithm>

uint32_t bssid_hash(const uint8_t mac[6]) {
  uint32_t h = 2166136261u;
  for (int i = 0; i < 6; i++) {
    h ^= mac[i];
    h *= 16777619u;
  }
  return h ? h : 1u;
}

bool radar_scan(Game &g, TravelRadar &r, const uint32_t *hashes, int count, int64_t now_sec, uint16_t day_key) {
  if (!hashes || count <= 0) return false;
  if (r.day_key != day_key) {
    r.day_key = day_key;
    r.day_count = 0;
  }
  int unseen = 0;
  const int capped = std::min(count, 32);
  for (int i = 0; i < capped; i++) {
    const uint32_t h = hashes[i];
    if (!h) continue;
    bool known = false;
    for (int j = 0; j < 64; j++) {
      if (r.seen[j] == h) { known = true; break; }
    }
    if (!known) {
      unseen++;
      r.seen[r.head] = h;
      r.head = (r.head + 1) & 63;
    }
  }
  if (unseen < 3 || r.day_count >= 2) return false;
  if (r.last_find != 0 && (now_sec - r.last_find) < 7200) return false;

  r.last_find = now_sec;
  r.day_count++;
  r.places_found++;
  g.shop.shells = uint16_t(std::min(9999, int(g.shop.shells) + 12));
  g.shell_pop = 2.f;
  g.heart = 1.5f;
  emote(g, Emote::Star, "new place!");
  g.sound = Sound::Gift;
  g.touched = true;
  return true;
}
