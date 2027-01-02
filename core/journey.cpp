#include "journey.h"
#include "inner.h"
#include "tree.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace journey {
namespace {

const PlaceDef PLACES_DEF[PLACES] = {
    {"alps", "Alps", Snow, Train, 1, RedNose, {"ski", "sledge", "snowman", "sauna"}, {"fondue", "cocoa"}, "Matterhorn", "edelweiss", "edelweiss!"},
    {"sardinia", "Sardinia", Beach, Boat, 1, Tan, {"swim", "snorkel", "sandcastle", "nap"}, {"fish", "gelato"}, "sea caves", "shell", "rare shell!"},
    {"italy", "Rome & Pisa", OldCity, Train, 1, Tan, {"tower", "ruins", "sketch", "coin"}, {"pizza", "gelato"}, "Colosseum", "lucky coin", "lucky coin!"},
};

const char *const TWIST_LINE[7] = {
    "lost my hat", "new friend!", "sudden rain", "cute dog!", "street song", "shiny stone", "funny cloud",
};

constexpr uint32_t DAY_SEC = 86400;
constexpr int PICS_PER_DAY = 4;
constexpr uint8_t PIC_HOURS[PICS_PER_DAY] = {10, 13, 15, 20};

uint32_t mix(uint32_t x) {
  x ^= x >> 16;
  x *= 0x7feb352du;
  x ^= x >> 15;
  x *= 0x846ca68bu;
  x ^= x >> 16;
  return x;
}

int day_of(const Game &g) { return int(g.life / 86400.0) + 1; }

int boldness(const Game &g) {
  if (const tree::Twig *t = tree::find(g, tree::id::bold)) return t->s;
  return g.trait[0];
}
int liveliness(const Game &g) {
  if (const tree::Twig *t = tree::find(g, tree::id::lively)) return t->s;
  return g.trait[1];
}
int curiosity(const Game &g) {
  if (const tree::Twig *t = tree::find(g, tree::id::curious)) return t->s;
  return g.trait[2];
}
bool cold_hater(const Game &g) {
  const tree::Twig *t = tree::find(g, tree::id::snow);
  return t && t->s < 0;
}

uint32_t end_sec(const Trip &t) {
  const uint32_t full = uint32_t(std::clamp<int>(t.days, 1, MAX_DAYS)) * DAY_SEC;
  if (t.active != 2) return full;
  const uint32_t to_evening = 20u >= t.start_hour ? 20u - t.start_hour : 24u + 20u - t.start_hour;
  const uint32_t call_end = (uint32_t(t.call_day) * 24u + to_evening) * 3600u;
  return std::min(full, std::max<uint32_t>(3600u, call_end));
}

// Pick activity for (day, half) given previous activity, never repeating twice in a row.
uint8_t pick_act(const Game &g, const Trip &t, int day, int half, int prev_act) {
  const PlaceDef &def = place_def(t.place);
  const int bold = boldness(g), live = liveliness(g), cur = curiosity(g);
  const bool hate_cold = cold_hater(g) && def.kind == Snow;
  int w[ACTS] = {10, 10, 10, 10};
  if (bold + live > 20) { w[0] += 28; w[1] += 22; w[2] -= 5; w[3] -= 6; }
  else if (bold + live < -20) { w[2] += 22; w[3] += 28; w[0] -= 6; w[1] -= 5; }
  if (cur > 20) w[2] += 16;
  if (hate_cold) { w[3] += 45; w[0] = std::max(1, w[0] - 8); w[1] = std::max(1, w[1] - 8); }
  const int bit = day * 2 + half;
  if (bit < 14 && (t.asked >> bit & 1)) {
    const int opt = t.choices >> bit & 1;
    if (opt == 0) { w[0] += 30; w[2] += 20; }
    else { w[1] += 30; w[3] += 20; }
  }
  if (prev_act >= 0 && prev_act < ACTS) w[prev_act] = 0;
  int total = 0;
  for (int i = 0; i < ACTS; i++) { w[i] = std::max(0, w[i]); total += w[i]; }
  if (total <= 0) return uint8_t((prev_act + 1) % ACTS);
  const uint32_t r = mix(t.seed ^ uint32_t(t.place * 997 + day * 131 + half * 53 + 17)) % uint32_t(total);
  int acc = 0;
  for (int i = 0; i < ACTS; i++) {
    acc += w[i];
    if (r < uint32_t(acc)) return uint8_t(i);
  }
  return uint8_t((prev_act + 1) % ACTS);
}

void record_pic(Game &g, const Moment &m, bool by_user) {
  const Trip &t = g.journey;
  Album &a = g.trip_album;
  uint8_t score = by_user ? 220 : m.thread_end ? 180 : m.kind == Activity ? 120 : m.kind == Evening ? 100 : 80;
  if (m.twist && !by_user) score = uint8_t(std::min(200, int(score) + 25));
  int slot = -1;
  for (int i = 0; i < MAX_PICS; i++) {
    if (a.pic[i].seq == 0) { slot = i; break; }
  }
  if (slot < 0) {
    int worst = -1;
    for (int i = 0; i < MAX_PICS; i++) {
      if (worst < 0 || a.pic[i].score < a.pic[worst].score ||
          (a.pic[i].score == a.pic[worst].score && a.pic[i].seq < a.pic[worst].seq)) {
        worst = i;
      }
    }
    if (worst < 0 || (!by_user && a.pic[worst].score > score)) return;
    slot = worst;
  }
  Pic &p = a.pic[slot];
  p = {};
  p.seq = a.next_seq++;
  if (!a.next_seq) a.next_seq = 1;
  p.place = t.place;
  p.kind = uint8_t(m.kind);
  p.thing = m.thing;
  p.day = m.day;
  p.hour = m.hour;
  p.score = score;
  p.flags = uint8_t((by_user ? 2 : 0) | (m.night ? 4 : 0) | (m.twist || m.thread_end ? 8 : 0));
  p.kin = kin(g);
  snprintf(p.line, sizeof p.line, "%s", m.caption ? m.caption : "");
}

void sync_pics(Game &g) {
  Trip &t = g.journey;
  if (!t.active) return;
  const uint32_t limit = std::min(t.elapsed, end_sec(t));
  const int max_days = std::clamp<int>(t.days, 1, MAX_DAYS);
  for (int d = 0; d < max_days; d++) {
    for (int k = 0; k < PICS_PER_DAY; k++) {
      const uint8_t idx = uint8_t(d * PICS_PER_DAY + k + 1);
      if (idx <= t.pics_synced) continue;
      // Find elapsed second for day d, target local hour PIC_HOURS[k]
      const int target_h = PIC_HOURS[k];
      const int dh = (target_h - int(t.start_hour) + 24) % 24;
      const uint32_t sec = uint32_t(d) * DAY_SEC + uint32_t(dh) * 3600u + 1800u;
      if (sec > limit) return;
      const Moment m = at(g, sec);
      if (m.kind != Sleep && m.kind != Transit) record_pic(g, m, false);
      t.pics_synced = idx;
    }
  }
}

void finish(Game &g, bool quiet) {
  Trip &t = g.journey;
  const PlaceDef &def = place_def(t.place);
  sync_pics(g);
  const uint8_t pl = t.place;
  t.active = 0;
  t.elapsed = 0;
  t.last_end_day = uint16_t(std::min(65535, day_of(g)));
  t.afterglow = def.afterglow;
  g.glow_t = 86400.f;  // 1 day of tan or red nose
  if (pl < 8) {
    t.souvenirs |= uint8_t(1u << pl);
    t.dishes |= uint8_t(1u << pl);
  }
  // TR3: needs at least as good as when he left (lower = better)
  g.hunger = std::min(g.hunger, float(t.left_need[0]));
  g.energy = std::min(g.energy, float(t.left_need[1]));
  g.fun = std::min(g.fun, std::min(10.f, float(t.left_need[2])));
  g.love = std::min(g.love, float(t.left_need[3]));
  g.asleep = g.nap = false;
  inner::put(g, false, HUT);
  g.dir = -1;
  g.fade = DOOR_TIME / 2;
  g.tools = 0;
  g.touched = true;
  // Grow 1-2 twigs from the trip
  tree::feed(g, tree::Feed::City);
  if (def.kind == Snow) tree::feed(g, tree::Feed::Snow);
  else if (def.kind == Beach) tree::feed(g, tree::Feed::Sun);
  else tree::feed(g, tree::Feed::Cook);
  g.moments |= 1u << int(::Moment::Returned);
  g.moments |= 1u << int(::Moment::Found);
  if (!quiet) {
    g.heart = 2.f;
    inner::say(g, Sound::Gift);
  }
}

}  // namespace

const PlaceDef &place_def(int idx) {
  return PLACES_DEF[idx >= 0 && idx < PLACES ? idx : 0];
}

int local_hour(const Trip &t, uint32_t elapsed_sec, int tz_delta_hours) {
  const int h = int((uint32_t(t.start_hour) + elapsed_sec / 3600u) % 24u) + tz_delta_hours;
  return (h % 24 + 24) % 24;
}

bool can_start(const Game &g, const Input &in) {
  (void)in;
  if (g.screen != Screen::Island || g.trip > 0 || g.journey.active) return false;
  if (stage(g) < Teen) return false;
  if (g.party > 0 || g.wedding) return false;  // not on birthday/party
  // Not before a wedding (sweetheart ready to wed)
  if (g.l.sweet != NOBODY && !g.l.wed && g.l.dates >= DATES) return false;
  // Not with an egg in the basket
  for (int i = 0; i < g.l.kids; i++) if (kid_age(g, i) < 0) return false;
  // At least a week at home between two long trips
  const int today_d = day_of(g);
  if (g.journey.last_end_day && today_d - int(g.journey.last_end_day) < 7) return false;
  return true;
}

bool start(Game &g, const Input &in, int place, int days) {
  if (!can_start(g, in)) return false;
  Trip &t = g.journey;
  t.active = 1;
  t.place = uint8_t(place >= 0 && place < PLACES ? place : 0);
  t.days = uint8_t(std::clamp(days, 1, MAX_DAYS));
  t.transport = uint8_t(place_def(t.place).transport);
  t.seed = mix(g.id ^ g.rng ^ uint32_t(g.life) ^ uint32_t(t.place * 7919 + t.days * 31));
  if (!t.seed) t.seed = 0x12345678u;
  t.start = int64_t(g.life);
  t.elapsed = 0;
  t.choices = 0;
  t.asked = 0;
  t.call_day = 0;
  t.start_hour = uint8_t(((in.hour % 24) + 24) % 24);
  t.with_family = g.l.wed ? 1 : 0;
  t.pics_synced = 0;
  t.left_need[0] = uint8_t(std::clamp(std::lround(g.hunger), 0l, 100l));
  t.left_need[1] = uint8_t(std::clamp(std::lround(g.energy), 0l, 100l));
  t.left_need[2] = uint8_t(std::clamp(std::lround(g.fun), 0l, 100l));
  t.left_need[3] = uint8_t(std::clamp(std::lround(g.love), 0l, 100l));
  g.errand = Go::None;
  g.doing = g.tools = g.taught = 0;
  goodbye(g);
  g.fade = DOOR_TIME / 2;
  g.touched = true;
  g.moments |= 1u << int(::Moment::Sailed);
  return true;
}

bool active(const Game &g) { return g.journey.active != 0; }

bool asking_choice(const Game &g) {
  const Trip &t = g.journey;
  if (t.active != 1) return false;
  const Moment m = now(g);
  if (m.kind == Transit || m.kind == Sleep) return false;
  const int half = m.hour < 12 ? 0 : m.hour >= 14 && m.hour < 18 ? 1 : -1;
  if (half < 0) return false;
  const int bit = int(m.day) * 2 + half;
  if (bit >= 14) return false;
  if (t.asked >> bit & 1) return false;
  // Ask during the first hour of the morning (9:00) or afternoon (14:00) block
  return m.hour == 9 || m.hour == 14;
}

void choose(Game &g, int opt) {
  Trip &t = g.journey;
  if (!t.active) return;
  const Moment m = now(g);
  const int half = m.hour < 13 ? 0 : 1;
  const int bit = int(m.day) * 2 + half;
  if (bit >= 14) return;
  t.asked |= uint16_t(1u << bit);
  if (opt) t.choices |= uint16_t(1u << bit);
  else t.choices &= uint16_t(~(1u << bit));
  g.touched = true;
}

bool call_home(Game &g) {
  Trip &t = g.journey;
  if (t.active != 1) return false;
  t.active = 2;
  t.call_day = uint8_t(std::min<uint32_t>(MAX_DAYS - 1, t.elapsed / DAY_SEC));
  g.touched = true;
  return true;
}

Moment at(const Game &g, uint32_t elapsed_sec) {
  const Trip &t = g.journey;
  const PlaceDef &def = place_def(t.place);
  const uint32_t total = end_sec(t);
  const uint32_t clamped = std::min(elapsed_sec, total);
  Moment m;
  m.day = uint8_t(std::min<uint32_t>(MAX_DAYS - 1, clamped / DAY_SEC));
  m.hour = uint8_t(local_hour(t, clamped));
  m.night = m.hour >= 21 || m.hour < 7;  // the same bedtime as at home
  m.twist = uint8_t(1 + (mix(t.seed ^ uint32_t(m.day * 2654435761u + 3)) % 7));
  if (clamped < 7200u) {
    m.kind = Transit;
    m.thing = t.transport;
    m.caption = "on the way";
    return m;
  }
  if (clamped + 3600u >= total) {
    m.kind = Transit;
    m.thing = t.transport;
    m.caption = "going home";
    return m;
  }
  if (m.night) {
    m.kind = Sleep;
    m.caption = "zzz";
    return m;
  }
  if (m.hour == 7 || m.hour == 8) {
    m.kind = Breakfast;
    m.thing = 0;
    m.caption = "breakfast";
    return m;
  }
  if (m.hour == 12 || m.hour == 13) {
    m.kind = Lunch;
    m.thing = uint8_t(mix(t.seed ^ uint32_t(m.day * 17u + 3u)) % MEALS);
    m.caption = def.meals[m.thing];
    return m;
  }
  if (m.hour == 18 || m.hour == 19) {
    m.kind = Dinner;
    m.thing = uint8_t(mix(t.seed ^ uint32_t(m.day * 31u + 5u)) % MEALS);
    m.caption = def.meals[m.thing];
    return m;
  }
  if (m.hour == 20 || m.hour == 21) {
    m.kind = Evening;
    m.thing = m.twist;
    const int last_day = std::max(0, int(total / DAY_SEC) - 1);
    if (int(m.day) >= last_day) {
      m.thread_end = true;
      m.thread_found = (mix(t.seed ^ uint32_t(t.choices)) & 3) != 0;
      m.caption = m.thread_found ? def.thread_found : "next time!";
    } else {
      m.caption = TWIST_LINE[(m.twist - 1) % 7];
    }
    return m;
  }
  // Morning (9..11) or Afternoon (14..17): step from day 0 so no activity repeats twice in a row
  int prev = -1;
  uint8_t picked = 0;
  const int target_half = m.hour < 12 ? 0 : 1;
  for (int d = 0; d <= int(m.day); d++) {
    const int max_h = (d == int(m.day)) ? target_half : 1;
    for (int h = 0; h <= max_h; h++) {
      picked = pick_act(g, t, d, h, prev);
      prev = picked;
    }
  }
  const int live = liveliness(g);
  const int bit = int(m.day) * 2 + target_half;
  const bool forced = bit < 14 && (t.asked >> bit & 1);
  if (target_half == 1 && !forced && live < -20 && (mix(t.seed ^ uint32_t(m.day * 101u + 7u)) % 100u) < 65u) {
    m.kind = Nap;
    m.thing = 3;
    m.caption = "nice nap";
    return m;
  }
  m.kind = Activity;
  m.thing = picked;
  if (cold_hater(g) && def.kind == Snow && picked == 3) m.caption = "too cold!";
  else m.caption = def.acts[picked];
  return m;
}

Moment now(const Game &g) { return at(g, g.journey.elapsed); }

void advance(Game &g, float seconds, bool quiet) {
  Trip &t = g.journey;
  if (!t.active) {
    if (g.glow_t > 0) {
      g.glow_t = std::max(0.f, g.glow_t - seconds);
      if (g.glow_t == 0) t.afterglow = NoGlow;
    }
    return;
  }
  if (!(seconds > 0)) return;
  const uint32_t limit = end_sec(t);
  const uint32_t add = uint32_t(std::min<double>(seconds, double(MAX_DAYS) * DAY_SEC + 60.0));
  t.elapsed = uint32_t(std::min<uint64_t>(uint64_t(t.elapsed) + add, uint64_t(MAX_DAYS) * DAY_SEC + 60u));
  // Keep needs snug and never worse than left_need (TR3)
  g.hunger = std::min(g.hunger, float(t.left_need[0]));
  g.energy = std::min(g.energy, float(t.left_need[1]));
  g.fun = std::min(g.fun, float(t.left_need[2]));
  g.love = std::min(g.love, float(t.left_need[3]));
  g.nap = false;
  sync_pics(g);
  if (t.elapsed >= limit) finish(g, quiet);
}

void snap(Game &g, bool by_user) {
  if (!g.journey.active) return;
  record_pic(g, now(g), by_user);
  g.touched = true;
}

int pic_count(const Game &g) {
  int c = 0;
  for (int i = 0; i < MAX_PICS; i++) c += g.trip_album.pic[i].seq != 0;
  return c;
}

void mend(Trip &t, Album &a) {
  if (t.active > 2) t.active = 0;
  t.place %= PLACES;
  t.days = uint8_t(std::clamp<int>(t.days, 1, MAX_DAYS));
  if (!t.active) t.days = 0;
  t.transport %= 3;
  t.call_day = uint8_t(std::min<int>(t.call_day, MAX_DAYS - 1));
  t.start_hour %= 24;
  t.with_family = t.with_family != 0;
  if (t.afterglow > RedNose) t.afterglow = NoGlow;
  t.elapsed = std::min<uint32_t>(t.elapsed, uint32_t(MAX_DAYS) * DAY_SEC);
  for (uint8_t &n : t.left_need) n = std::min<uint8_t>(n, 100);
  if (t.pics_synced > MAX_DAYS * PICS_PER_DAY) t.pics_synced = MAX_DAYS * PICS_PER_DAY;
  if (!a.next_seq) a.next_seq = 1;
  for (Pic &p : a.pic) {
    if (!p.seq) continue;
    p.place %= PLACES;
    p.kind %= 8;
    p.day %= MAX_DAYS;
    p.hour %= 24;
    p.line[sizeof(p.line) - 1] = 0;
  }
}

}  // namespace journey
