#include "outside.h"
#include "life.h"

int city_of(const Game &g) { return in_town(g) ? g.place - CITY : -1; }

void city_where(int city, float &lat, float &lon) {  // in the order of the towns in hub.cpp
  static const float at[CITIES][2] = {{48.86f, 2.35f}, {41.90f, 12.50f}, {40.71f, -74.01f}, {51.51f, -0.13f},
                                      {35.68f, 139.69f}, {30.04f, 31.24f}, {-22.91f, -43.17f}, {-33.87f, 151.21f}};
  const int i = city >= 0 && city < CITIES ? city : 0;
  lat = at[i][0];
  lon = at[i][1];
}

Outside outside(const Game &g, const Settings &s, const Input &in, const Air &home, const Air &town, int town_is, int64_t rtc) {
  const int city = city_of(g);
  static const Air nothing{};
  const Air &a = city < 0 ? home : city == town_is ? town : nothing;
  Outside o;
  o.known = a.at && rtc - a.at <= 3 * 3600 && (city >= 0 || s.place[0]);
  o.weather = o.known && s.weather;
  if (o.known) o.sky = a.r.sky, o.temp = a.r.temp, o.hum = a.r.hum;
  if (s.clock && in.dated) {
    if (city < 0) o.minute = in.now.h * 60 + in.now.mi;
    else if (a.at) o.minute = int(((rtc - 3600 + a.r.offset) % 86400 + 86400) % 86400 / 60);  // the chip runs on CET winter time
  }
  return o;
}
