#include "song.h"
#include <cctype>
#include <cmath>
#include <cstring>

namespace {
constexpr float LOWEST = 400, HIGHEST = 5000;  // what the small speaker can say

struct Reader {
  const char *p;
  char peek() { while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') p++; return char(std::tolower(uint8_t(*p))); }
  bool eat(char c) { if (peek() != c || !c) return false; p++; return true; }
  int number() {  // -1: there is none
    if (!std::isdigit(uint8_t(peek()))) return -1;
    int n = 0;
    while (std::isdigit(uint8_t(peek()))) { n = n * 10 + (*p++ - '0'); if (n > 9999) n = 9999; }
    return n;
  }
};
bool length_ok(int d) { return d >= 1 && d <= 32 && (d & (d - 1)) == 0; }
bool octave_ok(int o) { return o >= 3 && o <= 8; }

bool parse(const char *text, Song &s) {
  if (std::strlen(text) >= TUNE_TEXT) return false;
  const char *colon = std::strchr(text, ':');
  if (!colon) return false;
  Reader r{colon + 1};
  int len = 4, oct = 6, bpm = 63;  // what the format says when the text does not
  while (!r.eat(':')) {
    const char what = r.peek();
    if (!what) return false;
    r.p++;
    if (!r.eat('=')) return false;
    const int v = r.number();
    if (what == 'd' && length_ok(v)) len = v;
    else if (what == 'o' && octave_ok(v)) oct = v;
    else if (what == 'b' && v >= 25 && v <= 900) bpm = v;
    else return false;
    if (!r.eat(',') && r.peek() != ':') return false;
  }
  float hz[NOTES], low = HIGHEST, high = 0, total = 0;
  while (r.peek()) {
    if (s.count == NOTES) return false;
    int d = r.number();
    if (d < 0) d = len;
    static constexpr int8_t STEP[] = {9, 11, 0, 2, 4, 5, 7, 11};  // a .. h; h is what Germans call b
    const char c = r.peek();
    if (!length_ok(d) || !((c >= 'a' && c <= 'h') || c == 'p')) return false;
    r.p++;
    const bool sharp = r.eat('#');
    bool dot = r.eat('.');
    int o = r.number();
    if (o < 0) o = oct;
    dot |= r.eat('.');
    if (!octave_ok(o)) return false;
    float &f = hz[s.count];
    f = c == 'p' ? 0 : 440 * std::exp2((STEP[c - 'a'] + sharp - 9) / 12.f + o - 4);
    if (f > 0) low = std::fmin(low, f), high = std::fmax(high, f);
    const float ms = 240000.f / bpm / d * (dot ? 1.5f : 1);
    s.n[s.count++].ms = uint16_t(std::fmin(ms, 60000.f));
    total += ms;
    if (!r.eat(',') && r.peek()) return false;
  }
  if (high == 0 || total < 1000 || total > 90000) return false;
  float up = 1;
  while (low * up < LOWEST && high * up * 2 <= HIGHEST) up *= 2;  // the whole tune, so it stays the tune
  while (high * up > HIGHEST) up /= 2;
  for (int i = 0; i < s.count; i++) s.n[i].hz = uint16_t(std::lround(hz[i] * up));
  return true;
}

constexpr const char *FREE[FREE_TUNES] = {
    "Ode to Joy:d=4,o=5,b=160:e,e,f,g,g,f,e,d,c,c,d,e,e.,8d,2d,e,e,f,g,g,f,e,d,c,c,d,e,d.,8c,2c",
    "Greensleeves:d=8,o=6,b=120:a5,4c,d,e.,16f,e,4d,b5,g.5,16a5,b5,4c,a5,a.5,16g#5,a5,4b5,g#5,4e5,"
    "a5,4c,d,e.,16f,e,4d,b5,g.5,16a5,b5,c.,16b5,a5,g#.5,16f#5,g#5,4a.5,4a.5",
    "Fur Elise:d=8,o=5,b=150:e6,d#6,e6,d#6,e6,b,d6,c6,4a,p,c,e,a,4b,p,e,g#,b,4c6,p,e,"
    "e6,d#6,e6,d#6,e6,b,d6,c6,4a,p,c,e,a,4b,p,e,c6,b,2a"};
}  // namespace

bool read_song(const char *text, Song &out) {
  out.count = 0;
  if (text && parse(text, out)) return true;
  out.count = 0;
  return false;
}
float song_length(const Song &s) {
  int ms = 0;
  for (int i = 0; i < s.count; i++) ms += s.n[i].ms;
  return ms / 1000.f;
}
int song_at(const Song &s, float t) {
  float end = 0;
  for (int i = 0; i < s.count && t >= 0; i++) if (t < (end += s.n[i].ms / 1000.f)) return i;
  return -1;
}
int song_hz(const Song &s, float t) {
  float end = 0;
  for (int i = 0; i < s.count && t >= 0; i++) {
    end += s.n[i].ms / 1000.f;
    if (t < end) return end - t < std::fmin(.02f, s.n[i].ms / 4000.f) ? 0 : s.n[i].hz;  // let go, so two of the same are two
  }
  return 0;
}
const Song &duet_tune() {
  static Song *const s = new Song();
  if (!s->count) read_song("duet:d=8,o=4,b=112:c,e,g,e,e5,g5,c6,g5,d,f,a,f,f5,a5,d6,a5,e,g,b,g,g5,b5,e6,b5,g,f,e,d,e5,d5,c5,4p,c,c5,e,e5,g,g5,4c,c6", *s);
  return *s;
}
const Song &free_tune(int i) {
  static Song *const all = new Song[FREE_TUNES]();  // on the heap: fixed memory is full
  Song &s = all[i < 0 || i >= FREE_TUNES ? 0 : i];
  if (!s.count) read_song(FREE[&s - all], s);
  return s;
}
