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
