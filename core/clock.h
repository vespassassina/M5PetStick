#pragma once
#include <cstdint>
// The clock chip keeps Central European winter time all year. Summer time is added when shown.
struct Clock {
  int y = 2026, mo = 12, d = 29, h = 12, mi = 0;
  bool operator==(const Clock &o) const { return y == o.y && mo == o.mo && d == o.d && h == o.h && mi == o.mi; }
};
float moon_phase(const Clock &c);       // 0 new, .5 full
int days_in(int year, int month);
int64_t seconds(const Clock &c);         // since 1970-01-01, no zone applied
Clock from_seconds(int64_t s);
Clock local_time(int64_t winter);        // winter time -> what the wall clock says
int64_t from_local(const Clock &local);  // and back
int zone_shift(int64_t utc, int offset);  // seconds from the Central European wall clock to that of a place
