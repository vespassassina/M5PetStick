#pragma once
#include <cctype>
#include <cstring>
// JSON: the top level of one object, and no more. For the .cpp files of core only.
namespace {
struct Scan {
  const char *p, *end;
  void space() { while (p < end && strchr(" \t\r\n", *p) && *p) p++; }
  bool eat(char c) { space(); if (p < end && *p == c) { p++; return true; } return false; }
  int hex4() {
    if (end - p < 4) return -1;
    int v = 0;
    for (int i = 0; i < 4; i++, p++) {
      const int c = tolower((unsigned char)*p);
      if (!isxdigit(c)) return -1;
      v = v * 16 + (c <= '9' ? c - '0' : c - 'a' + 10);
    }
    return v;
  }
  // The string at p as plain ASCII. What does not fit is dropped and cut says so. False: no whole string.
  bool text(char *out, size_t cap, bool &cut) {
    size_t n = 0;
    auto put = [&](const char *s) {
      for (; *s; s++) { if (n + 1 < cap) out[n++] = *s; else cut = true; }
      if (cap) out[n] = 0;
    };
    cut = false;
    if (cap) *out = 0;
    if (!eat('"')) return false;
    while (p < end) {
      unsigned char c = *p++;
      if (c == '"') return true;
      long u = c;
      if (c == '\\') {
        if (p == end) return false;
        c = *p++;
        if (c == 'u') {
          u = hex4();
          if (u < 0) return false;
          if (u >= 0xD800 && u < 0xDC00) {
            if (end - p < 6 || p[0] != '\\' || p[1] != 'u') return false;
            p += 2;
            if (hex4() < 0) return false;
            u = 0x1F600;  // no letter lives up there
          }
        } else if (c && strchr("nrtbf", c)) u = c == 'n' ? '\n' : c == 't' ? ' ' : 0;
        else u = c;
      } else if (c >= 0x80) {
        const int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        u = more == 3 ? c & 7 : more == 2 ? c & 15 : more == 1 ? c & 31 : 0;
        for (int i = 0; i < more; i++) {
          if (p == end) return false;
          if ((*p & 0xC0) != 0x80) { u = 0; break; }
          u = u << 6 | (*p++ & 0x3F);
        }
      }
      put(plain(u));
    }
    return false;
  }
  char one[2] = {};
  const char *plain(long u) {
    static const char *const LATIN[] = {  // 0xC0 .. 0xFF
        "A", "A", "A", "A", "A", "A", "AE", "C", "E", "E", "E", "E", "I", "I", "I", "I", "D", "N", "O", "O", "O", "O", "O", "x", "O", "U", "U", "U", "U", "Y", "Th", "ss",
        "a", "a", "a", "a", "a", "a", "ae", "c", "e", "e", "e", "e", "i", "i", "i", "i", "d", "n", "o", "o", "o", "o", "o", "/", "o", "u", "u", "u", "u", "y", "th", "y"};
    if (u == '\n' || (u >= 32 && u < 127)) { one[0] = char(u); return one; }
    if (u >= 0xC0 && u <= 0xFF) return LATIN[u - 0xC0];
    switch (u) {
      case 0xA0: case 0x202F: case 0x2009: return " ";
      case 0x2018: case 0x2019: return "'";
      case 0x201C: case 0x201D: case 0xAB: case 0xBB: return "\"";
      case 0x2013: case 0x2014: case 0x2212: return "-";
      case 0x2026: return "...";
      case 0x2022: return "*";
      case 0x20AC: return "EUR";
      case 0xB0: return " deg";
    }
    return "";
  }
  // A whole number, held to 0 .. 9999. False: anything else, a fraction too.
  bool count(int &out) {
    space();
    const bool minus = p < end && *p == '-';
    if (minus) p++;
    if (p == end || !isdigit((unsigned char)*p)) return false;
    int v = 0;
    for (; p < end && isdigit((unsigned char)*p); p++) if (v < 9999) v = v * 10 + *p - '0';
    if (p < end && strchr(".eE", *p) && *p) return false;
    out = minus ? 0 : v > 9999 ? 9999 : v;
    return true;
  }
  bool number(long long &out) {  // a whole number, any size that matters
    space();
    const bool minus = p < end && *p == '-';
    if (minus) p++;
    if (p == end || !isdigit((unsigned char)*p)) return false;
    long long v = 0;
    for (; p < end && isdigit((unsigned char)*p); p++) if (v < 100000000000000LL) v = v * 10 + *p - '0';
    if (p < end && strchr(".eE", *p) && *p) return false;
    out = minus ? -v : v;
    return true;
  }
  bool skip() {  // any value
    space();
    if (p == end) return false;
    bool cut;
    if (*p == '"') return text(nullptr, 0, cut);
    int deep = 0;
    while (p < end) {
      if (*p == '"') { if (!text(nullptr, 0, cut)) return false; }
      else {
        if (*p == '{' || *p == '[') deep++;
        if (*p == '}' || *p == ']') { if (!deep) return true; if (!--deep) { p++; return true; } }
        if (*p == ',' && !deep) return true;
        p++;
      }
    }
    return false;
  }
};
// f(key, scan) reads the value it wants and returns true, or false to have it skipped. True: the object was whole.
template <class F> bool each(const char *p, size_t len, F f, size_t *used = nullptr) {  // used: up to its end
  Scan s{p, p + len};
  if (!s.eat('{')) return false;
  auto done = [&] { if (!s.eat('}')) return false; if (used) *used = size_t(s.p - p); return true; };
  if (done()) return true;
  do {
    char key[16];
    bool cut;
    if (!s.text(key, sizeof key, cut) || !s.eat(':')) return false;
    const char *at = (s.space(), s.p);
    if (cut || !f(key, s)) { s.p = at; if (!s.skip()) return false; }
  } while (s.eat(','));
  return done();
}
}  // namespace
