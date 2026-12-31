#include "sense.h"
#include <algorithm>
#include <cmath>

bool picked_up(Rest &r, float x, float y, float z) {
  const float moved = std::max({std::fabs(x - r.x), std::fabs(y - r.y), std::fabs(z - r.z)});
  const bool up = moved > .15f && r.still >= 10;
  r.still = r.still >= 0 && moved < .15f ? std::min(r.still + 1, 10) : 0;
  r.x = x;
  r.y = y;
  r.z = z;
  return up;
}

int battery_percent(int mv) {  // a small lithium cell, resting
  static const int V[] = {3300, 3600, 3680, 3730, 3800, 3870, 3950, 4050, 4150}, P[] = {0, 10, 20, 30, 50, 60, 75, 88, 100};
  if (mv <= V[0]) return 0;
  for (int i = 1; i < 9; i++)
    if (mv < V[i]) return P[i - 1] + (P[i] - P[i - 1]) * (mv - V[i - 1]) / (V[i] - V[i - 1]);
  return 100;
}

bool plugged(Supply &s, bool line, int mv) {  // a cell that keeps falling is not on a charger
  if (!line) s.peak = 0;
  else s.peak = std::max(s.peak, mv);
  return line && mv > s.peak - 150;
}

float lean(Lean &l, float y, float dt, bool &moved) {
  moved = std::fabs(y - l.at) > .15f;
  if (moved) l = {0, y};
  l.held += dt;
  const float over = std::fabs(y) - .15f;
  if (over <= 0 || l.held > 20) return 0;
  return std::copysign(std::min(1.f, over / .45f), y);
}

int steps(Steps &s, float x, float y, float z, float dt) {
  const float g = std::sqrt(x * x + y * y + z * z), up = g - s.mean;
  s.mean += up * std::min(1.f, dt);
  s.since += dt;
  if (s.since > 1.2f) s.row = 0;
  if (up < .03f) s.armed = true;
  if (up < .12f || !s.armed) return 0;
  s.armed = false;
  if (s.since < .3f) { s.row = 0; s.since = 0; return 0; }  // too fast for legs
  s.row = s.since > 1.0f ? 1 : s.row + 1;
  s.since = 0;
  return s.row < 4 ? 0 : s.row == 4 ? 4 : 1;
}

bool audible(float since) { return since <= 10; }

Power power_policy(int battery, bool on_usb, float idle_sec) {
  if (on_usb) return {false, 20, 1800};  // on charger: full brightness, 30 min timeout
  const bool dim = idle_sec >= 30.f;
  const int fps = dim ? 5 : 20;
  int sleep_sec = 30;
  if (battery > 50) sleep_sec = 600;     // >50%: up to 10 min dimmed
  else if (battery >= 15) sleep_sec = 30 + (battery - 15) * (600 - 30) / 35;  // proportional 15..50%
  return {dim, fps, sleep_sec};
}

MicEvent mic_detect(Mic &m, const short *pcm, int count, float dt) {
  if (m.cool > 0.f) m.cool = std::max(0.f, m.cool - dt);
  if (!pcm || count <= 0) return MicEvent::None;
  long mean = 0;
  for (int i = 0; i < count; i++) mean += pcm[i];
  mean /= count;
  long sum_abs = 0;
  int peak = 0;
  for (int i = 0; i < count; i++) {
    const int v = std::abs(int(pcm[i]) - int(mean));
    sum_abs += v;
    if (v > peak) peak = v;
  }
  const float level = float(sum_abs) / float(count);
  const float floor_lvl = std::max(250.f, m.avg);
  m.avg += (level - m.avg) * std::min(1.f, dt * 1.5f);
  if (m.cool > 0.f) return MicEvent::None;

  // Sharp impulse (high crest factor) -> Clap
  if (peak > 4500 && float(peak) > level * 2.8f && float(peak) > floor_lvl * 5.f) {
    m.blow_s = 0.f;
    m.cool = 0.8f;
    return MicEvent::Clap;
  }
  // Sustained breath/wind noise -> Blow
  if (level > std::max(1400.f, floor_lvl * 2.2f) && float(peak) <= level * 3.2f) {
    m.blow_s += dt;
    if (m.blow_s >= 0.25f) {
      m.blow_s = 0.f;
      m.cool = 1.0f;
      return MicEvent::Blow;
    }
  } else {
    m.blow_s = std::max(0.f, m.blow_s - dt * 2.f);
  }
  return MicEvent::None;
}
