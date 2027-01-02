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

bool pocketed(Pocket &p, float x, float y, float z, float dt) {
  const float moved = std::max({std::fabs(x - p.x), std::fabs(y - p.y), std::fabs(z - p.z)});
  const bool hard = x * x + y * y + z * z > 4;  // over 2 g, as a shake is
  p.calm = moved > .15f ? 0 : p.calm + dt;
  if (p.calm > 1.5f) p.busy = 0, p.knocks = 0;
  else p.busy += dt;
  if (hard && !p.hard && p.knocks < 3) p.knocks++;
  p.hard = hard;
  p.x = x;
  p.y = y;
  p.z = z;
  return p.busy >= 5 && p.knocks >= 3;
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

Power power_policy(int battery, bool on_usb, float idle_sec, int sleep_set) {
  if (on_usb) return {false, 20, 1800, idle_sec >= 30.f};  // on charger: full brightness, Desk Dock after 30 s
  const bool dim = idle_sec >= 30.f;
  const int fps = dim ? 5 : 20;
  int sleep_sec = 30;
  if (battery > 50) sleep_sec = 600;
  else if (battery >= 15) sleep_sec = 30 + (battery - 15) * (600 - 30) / 35;  // proportional 15..50%
  return {dim, fps, std::min(sleep_set, sleep_sec), false};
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

bool face_down(FaceDown &f, float ax, float ay, float az, float dt) {
  if (az < -0.75f && std::fabs(ax) < 0.45f && std::fabs(ay) < 0.45f) {
    f.held += dt;
    if (f.held >= 0.8f) f.down = true;
  } else if (az > -0.40f) {
    f.held = 0.f;
    f.down = false;
  }
  return f.down;
}

FlickEvent flick_detect(Flick &f, float ax, float /*ay*/, float az, float dt) {
  if (f.cool > 0.f) f.cool = std::max(0.f, f.cool - dt);
  const float dx = f.init ? (ax - f.prev_x) : 0.f;
  const float dz = f.init ? (az - f.prev_z) : 0.f;
  f.prev_x = ax;
  f.prev_z = az;
  f.init = true;
  if (f.cool > 0.f) return FlickEvent::None;
  if (dx > 1.1f || ax > 1.8f) {
    f.cool = 0.8f;
    return FlickEvent::Cast;
  }
  if (dz > 1.1f || az > 2.0f) {
    f.cool = 0.6f;
    return FlickEvent::Yank;
  }
  return FlickEvent::None;
}

int beat_detect(Beat &b, const short *pcm, int count, float dt) {
  b.since += dt;
  if (b.cool > 0.f) b.cool = std::max(0.f, b.cool - dt);
  if (b.since > 1.3f) { b.hits = 0; b.last_gap = 0.f; }
  if (!pcm || count <= 0) return 0;
  long mean = 0;
  for (int i = 0; i < count; i++) mean += pcm[i];
  mean /= count;
  long sum_abs = 0;
  for (int i = 0; i < count; i++) sum_abs += std::abs(int(pcm[i]) - int(mean));
  const float level = float(sum_abs) / float(count);
  const float thresh = std::max(900.f, b.avg * 1.65f);
  b.avg += (level - b.avg) * std::min(1.f, dt * 1.8f);
  if (b.cool > 0.f || level <= thresh) return 0;
  if (b.since >= 0.30f && b.since <= 1.00f) {
    const bool steady = (b.last_gap <= 0.f) || (std::fabs(b.since - b.last_gap) <= b.last_gap * 0.25f);
    b.hits = steady ? (b.hits + 1) : 1;
    b.last_gap = b.since;
    b.since = 0.f;
    if (b.hits >= 3) {
      const int bpm = std::clamp(int(60.f / b.last_gap + 0.5f), 60, 200);
      b.hits = 0;
      b.cool = 2.5f;
      return bpm;
    }
  } else if (b.since > 1.00f) {
    b.hits = 1;
    b.last_gap = 0.f;
    b.since = 0.f;
  }
  return 0;
}
