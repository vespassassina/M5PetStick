#include "web.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

bool valid(const Settings &s) {
  return s.version == 3 && s.bright >= 1 && s.bright <= 3 && (s.sleep == 30 || s.sleep == 60 || s.sleep == 120) &&
         memchr(s.ssid, 0, sizeof s.ssid) && memchr(s.pass, 0, sizeof s.pass) && memchr(s.place, 0, sizeof s.place) &&
         memchr(s.found, 0, sizeof s.found) && std::fabs(s.lat) <= 90 && std::fabs(s.lon) <= 180;
}

static int hex(char c) {
  return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}
static bool decode(const char *p, const char *end, char *out, size_t cap) {
  size_t n = 0;
  while (p < end) {
    int c = (unsigned char)*p++;
    if (c == '+') c = ' ';
    else if (c == '%') {
      if (end - p < 2 || hex(p[0]) < 0 || hex(p[1]) < 0) return false;
      c = hex(p[0]) * 16 + hex(p[1]);
      p += 2;
    }
    if (c < 32 || c == 127 || n + 1 >= cap) return false;
    out[n++] = char(c);
  }
  out[n] = 0;
  return true;
}
static bool whole(const char *s, long long lo, long long hi, long long &v) {
  if (!*s || strlen(s) > 11) return false;
  char *end;
  v = strtoll(s, &end, 10);
  return !*end && v >= lo && v <= hi;
}

void moved(Settings &s, const char *was) {
  if (strcmp(s.place, was)) { s.located = 0; memset(s.found, 0, sizeof s.found); }
  if (!s.place[0]) { s.rise = Settings().rise; s.set = Settings().set; }
}

bool fetched(Settings &now, const Settings &got) {
  if (strcmp(now.place, got.place)) return false;
  now.located = got.located;
  now.lat = got.lat;
  now.lon = got.lon;
  memcpy(now.found, got.found, sizeof now.found);
  now.rise = got.rise;
  now.set = got.set;
  now.shift = got.shift;
  return true;
}

bool parse_form(const char *body, size_t len, Form &f) {
  Form n = f;
  n.utc = n.offset = 0;
  n.s.sound = 0;  // a box left empty is not sent
  n.s.claude = 0;
  n.s.weather = n.s.clock = n.s.moods = n.s.names = 0;
  n.code[0] = 0;
  bool has_pass = false;
  for (const char *p = body, *stop = body + len; p < stop;) {
    const char *amp = (const char *)memchr(p, '&', stop - p), *end = amp ? amp : stop;
    const char *eq = (const char *)memchr(p, '=', end - p);
    if (eq) {
      auto is = [&](const char *key) { return size_t(eq - p) == strlen(key) && !memcmp(p, key, eq - p); };
      auto text = [&](char *out, size_t cap) { memset(out, 0, cap); return decode(eq + 1, end, out, cap); };
      char num[16];
      long long v = 0;
      auto number = [&](long long lo, long long hi) { return text(num, sizeof num) && whole(num, lo, hi, v); };
      bool ok = true;
      if (is("ssid")) ok = text(n.s.ssid, sizeof n.s.ssid);
      else if (is("pass")) { if (eq + 1 < end) { ok = text(n.s.pass, sizeof n.s.pass) && strlen(n.s.pass) >= 8; has_pass = true; } }
      else if (is("place")) ok = text(n.s.place, sizeof n.s.place);
      else if (is("sound")) n.s.sound = 1;
      else if (is("claude")) n.s.claude = 1;
      else if (is("weather")) n.s.weather = 1;
      else if (is("clock")) n.s.clock = 1;
      else if (is("moods")) n.s.moods = 1;
      else if (is("names")) n.s.names = 1;
      else if (is("bright")) { ok = number(1, 3); n.s.bright = uint8_t(v); }
      else if (is("sleep")) { ok = number(30, 120); n.s.sleep = int16_t(v); }
      else if (is("utc")) { ok = number(1767225600, 4102444800); n.utc = v; }  // 2026 .. 2099
      else if (is("off")) { ok = number(-14 * 3600, 14 * 3600); n.offset = int(v); }
      else if (is("brain")) {
        char url[96];
        ok = text(url, sizeof url);
        if (ok && !*url) n.brain = Brain();
        else ok = ok && parse_brain(url, n.brain);
      }
      else if (is("code")) { char c[24]; ok = text(c, sizeof c) && (!*c || desk_code(c, n.code)); }
      if (!ok) return false;
    }
    p = end + 1;
  }
  const bool same = !strcmp(n.brain.host, f.brain.host) && n.brain.port == f.brain.port && n.brain.tls == f.brain.tls;
  if (n.code[0]) {
    if (!n.brain.host[0]) return false;
    memset(n.brain.token, 0, sizeof n.brain.token);
  } else if (same) n.brain = f.brain;  // the token goes to nobody else
  if (!has_pass && strcmp(n.s.ssid, f.s.ssid)) memset(n.s.pass, 0, sizeof n.s.pass);
  moved(n.s, f.s.place);
  if (!valid(n.s)) return false;
  f = n;
  return true;
}

// Finds "key": after p. Enough for two known replies; not a JSON reader.
static const char *after(const char *p, const char *key) {
  p = p ? strstr(p, key) : nullptr;
  return p ? p + strlen(key) : nullptr;
}
static bool real(const char *p, double lo, double hi, double &v) {
  if (!p) return false;
  char *end;
  v = strtod(p, &end);
  return end != p && v >= lo && v <= hi;
}

int form_tune(const char *body, size_t len, char out[TUNE_TEXT]) {
  out[0] = 0;
  for (const char *p = body, *stop = body + len; p < stop;) {
    const char *amp = (const char *)memchr(p, '&', stop - p), *end = amp ? amp : stop;
    if (end - p >= 5 && !memcmp(p, "tune=", 5)) {
      bool ok = decode(p + 5, end, out, TUNE_TEXT);
      for (const char *c = out; ok && *c; c++) ok = (unsigned char)*c < 127;
      static Song s;  // one server task
      if (ok && (!*out || read_song(out, s))) return 1;
      out[0] = 0;
      return -1;
    }
    p = end + 1;
  }
  return 0;
}
void upgrade(Settings &s) {
  if (s.version == 1) s.version = 2, s.weather = s.clock = 1;
  if (s.version == 2) s.version = 3, s.moods = s.names = 1;
}

bool load_settings(const void *blob, size_t len, Settings &s) {
  if (len != sizeof s && len != offsetof(Settings, moods)) return false;  // version 1 and 2 ended there
  Settings kept;
  memcpy(&kept, blob, len);
  upgrade(kept);
  if (!valid(kept)) return false;
  s = kept;
  return true;
}
Sky sky_of(int w) {
  if (w >= 95) return Sky::Storm;
  if ((w >= 71 && w <= 77) || w == 85 || w == 86) return Sky::Snow;
  if (w >= 51) return Sky::Rain;
  if (w >= 45) return Sky::Fog;
  return w >= 3 ? Sky::Overcast : w == 2 ? Sky::Clouds : Sky::Clear;
}

bool parse_weather(const char *json, Report &r) {
  double code, offset;
  const char *daily = after(json, "\"daily\":{");
  const char *rise = after(daily, "\"sunrise\":[\""), *set = after(daily, "\"sunset\":[\"");
  int d[2], h[2], m[2];
  if (!real(after(after(json, "\"current\":{"), "\"weather_code\":"), 0, 99, code) ||
      !real(after(json, "\"utc_offset_seconds\":"), -14 * 3600, 14 * 3600, offset) || !rise || !set ||
      sscanf(rise, "%*4d-%*2d-%2dT%2d:%2d", d, h, m) != 3 || sscanf(set, "%*4d-%*2d-%2dT%2d:%2d", d + 1, h + 1, m + 1) != 3)
    return false;
  for (int i = 0; i < 2; i++)
    if (h[i] < 0 || h[i] > 23 || m[i] < 0 || m[i] > 59) return false;
  r = {sky_of(int(code)), h[0] * 60 + m[0], h[1] * 60 + m[1], int(offset)};
  double v;
  if (real(after(after(json, "\"current\":{"), "\"temperature_2m\":"), -90, 70, v)) r.temp = int(std::lround(v));
  if (real(after(after(json, "\"current\":{"), "\"relative_humidity_2m\":"), 0, 100, v)) r.hum = int(std::lround(v));
  if (r.rise == r.set) r.rise = d[0] == d[1] ? 1470 : -30, r.set = 1470;  // polar night, polar day
  return true;
}

bool parse_place(const char *json, Settings &s) {
  const char *first = after(json, "\"results\":[{"), *name = after(first, "\"name\":\"");
  double lat, lon;
  if (!name || !real(after(first, "\"latitude\":"), -90, 90, lat) || !real(after(first, "\"longitude\":"), -180, 180, lon)) return false;
  size_t n = 0;
  while (name[n] && name[n] != '"') n += name[n] == '\\' && name[n + 1] ? 2 : 1;
  memset(s.found, 0, sizeof s.found);
  if (n < sizeof s.found) memcpy(s.found, name, n);  // a longer one is not shown
  s.lat = std::round(lat * 100) / 100;               // about a kilometre: enough for the weather
  s.lon = std::round(lon * 100) / 100;
  s.located = 1;
  return true;
}

bool json_text(const char *in, char *out, size_t cap) {
  size_t n = 0;
  auto put = [&](char c) { if (n < cap) out[n] = c; n++; };
  put('"');
  for (; *in; in++) {
    const unsigned char c = *in;
    if (c < 32) {
      char u[8];
      snprintf(u, sizeof u, "\\u%04x", c);
      for (char *p = u; *p; p++) put(*p);
      continue;
    }
    if (c == '"' || c == '\\') put('\\');
    put(char(c));
  }
  put('"');
  put(0);
  return n <= cap;
}

bool url_text(const char *in, char *out, size_t cap) {
  size_t n = 0;
  for (; *in; in++) {
    const unsigned char c = *in;
    if (n + 4 > cap) return false;
    if ((c >= '0' && c <= '9') || ((c | 32) >= 'a' && (c | 32) <= 'z') || c == '-' || c == '_' || c == '.') out[n++] = char(c);
    else n += snprintf(out + n, 4, "%%%02X", c);
  }
  if (n >= cap) return false;
  out[n] = 0;
  return true;
}

size_t dns_answer(uint8_t *p, size_t len, size_t cap, const uint8_t ip[4]) {
  if (len < 17 || (p[2] & 0xF8) || p[4] || p[5] != 1) return 0;  // one plain question
  size_t at = 12;
  while (at < len && p[at]) {
    if (p[at] > 63) return 0;
    at += p[at] + 1;
  }
  if (at + 5 > len) return 0;
  at++;
  const bool a = !p[at] && p[at + 1] == 1 && !p[at + 2] && p[at + 3] == 1;
  at += 4;
  if (a && at + 16 > cap) return 0;
  p[2] = 0x84 | (p[2] & 1);
  p[3] = 0;
  memset(p + 6, 0, 6);
  if (!a) return at;
  p[7] = 1;
  const uint8_t rr[12] = {0xC0, 12, 0, 1, 0, 1, 0, 0, 0, 10, 0, 4};
  memcpy(p + at, rr, 12);
  memcpy(p + at + 12, ip, 4);
  return at + 16;
}
