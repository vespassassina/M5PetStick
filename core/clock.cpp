#include "clock.h"
#include <cmath>

int days_in(int y, int m) {
  static const int n[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  return n[m - 1] + (m == 2 && y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
}
static int64_t days(int y, int m, int d) {  // since 1970-01-01, for 1970 and later
  y -= m <= 2;
  const int era = y / 400, yoe = y % 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  return era * 146097LL + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}
int64_t seconds(const Clock &c) { return days(c.y, c.mo, c.d) * 86400 + c.h * 3600 + c.mi * 60; }
Clock from_seconds(int64_t s) {
  if (s < 0) s = 0;
  Clock c;
  int64_t n = s / 86400;
  c.y = 1970;
  c.mo = 1;
  for (int len; n >= (len = 337 + days_in(c.y, 2)); c.y++) n -= len;
  for (int len; n >= (len = days_in(c.y, c.mo)); c.mo++) n -= len;
  c.d = int(n) + 1;
  c.h = s % 86400 / 3600;
  c.mi = s % 3600 / 60;
  return c;
}
static int64_t last_sunday_2am(int y, int m) {
  const int64_t d = days(y, m, days_in(y, m));
  return (d - (d + 4) % 7) * 86400 + 2 * 3600;  // 1970-01-01 was a Thursday
}
static bool summer(int64_t winter) {  // 01:00 UTC on the last Sundays of March and October
  const int y = from_seconds(winter).y;
  return winter >= last_sunday_2am(y, 3) && winter < last_sunday_2am(y, 10);
}
Clock local_time(int64_t w) { return from_seconds(w + (summer(w) ? 3600 : 0)); }
int64_t from_local(const Clock &c) {
  const int64_t s = seconds(c);
  return summer(s - 3600) ? s - 3600 : s;
}
int zone_shift(int64_t utc, int offset) { return int(utc + offset - utc % 60 - seconds(local_time(utc + 3600))); }

float moon_phase(const Clock &c) {
  const double days = (seconds(c) - seconds({2000, 1, 6, 18, 14})) / 86400., month = 29.53059;  // from a known new moon
  const double turns = days / month;
  return float(turns - std::floor(turns));
}
