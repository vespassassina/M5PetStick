#include "pack.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "draw.h"
#include "json.h"

constexpr uint32_t MAGIC = 0x31474843;  // "CHG1"
constexpr uint32_t PLAYABLE = 600 * 1024;

static int unpack(const char *s, uint8_t *out, int most) {  // base64, -1: not that
  uint32_t v = 0;
  int bits = 0, n = 0;
  for (; *s && *s != '='; s++) {
    const char c = *s;
    const int d = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;
    if (d < 0 || n >= most) return -1;
    v = v << 6 | d, bits += 6;
    if (bits >= 8) bits -= 8, out[n++] = uint8_t(v >> bits);
  }
  return n;
}
static bool plain_name(const char *s) {  // one file, in no folder
  return *s && *s != '.' && !strchr(s, '/') && !strchr(s, '\\');
}

bool Pack::load(PackDir &d) const {
  if (!flash.read(0, &d, sizeof d) || d.magic != MAGIC || d.count > PACK_FILES) return false;
  d.name[sizeof d.name - 1] = 0;
  for (uint32_t i = 0; i < d.count; i++) {
    PackFile &f = d.file[i];
    f.name[sizeof f.name - 1] = 0;
    if (f.at < SECTOR || f.at > flash.size() || f.size > flash.size() - f.at) return false;
  }
  return true;
}
void Pack::stop() {
  taking = open = false;
  coming = -1;
}

int Pack::line(const char *p, size_t len, char *out, size_t cap) {
  char cmd[16] = {}, name[40] = {};
  *data = 0;
  long long size = -1;
  bool long_name = false, long_data = false;
  if (!each(p, len, [&](const char *k, Scan &j) {
        bool cut = false;
        if (!strcmp(k, "cmd")) return j.text(cmd, sizeof cmd, cut);
        if (!strcmp(k, "name") || !strcmp(k, "path")) {
          if (!j.text(name, sizeof name, cut)) return false;
          long_name = cut || strlen(name) > 31;
          return true;
        }
        if (!strcmp(k, "d")) {
          if (!j.text(data, sizeof data, cut)) return false;
          long_data = cut;
          return true;
        }
        if (!strcmp(k, "total") || !strcmp(k, "size")) return j.number(size);
        return false;
      }))
    return 0;
  const bool begin = !strcmp(cmd, "char_begin"), file = !strcmp(cmd, "file"), chunk = !strcmp(cmd, "chunk");
  const bool shut = !strcmp(cmd, "file_end"), end = !strcmp(cmd, "char_end");
  if (!begin && !file && !chunk && !shut && !end) return 0;

  const char *why = nullptr;
  uint32_t n = 0;
  const uint32_t room = std::min(PACK_MOST, flash.size() - SECTOR);
  if (begin) {
    stop();
    if (size < 0 || size > room) why = "too big";
    else if (!flash.erase(0)) why = "flash";  // the old one is gone from here on
    else {
      dir = {};
      snprintf(dir.name, sizeof dir.name, "%.31s", name);
      taking = true, total = uint32_t(size), had = 0, at = clean = SECTOR;
      coming = 0;
    }
    turn++;
  } else if (!taking) {
    why = "not begun";
  } else if (file) {
    if (open) why = "one at a time";
    else if (long_name || !plain_name(name)) why = "bad name";
    else if (dir.count >= PACK_FILES) why = "too many";
    else if (size < 0 || size > room || at + size > flash.size()) why = "too big";
    else {
      PackFile &f = dir.file[dir.count];
      snprintf(f.name, sizeof f.name, "%.31s", name);
      f.at = at, f.size = uint32_t(size);
      open = true, got = 0;
    }
  } else if (chunk) {
    const int m = long_data ? -1 : unpack(data, raw, sizeof raw);
    PackFile &f = dir.file[open ? dir.count : 0];
    if (!open) why = "no file";
    else if (m < 0) why = "bad data";
    else if (got + m > f.size) why = "too long";
    else {
      while (!why && clean < f.at + got + m) {  // erased just ahead of the writing
        if (flash.erase(clean)) clean += SECTOR;
        else why = "flash";
      }
      if (!why && m && !flash.write(f.at + got, raw, m)) why = "flash";
      if (!why) {
        got += m, had += m;
        n = got;
        coming = total ? int(std::min<uint64_t>(99, uint64_t(had) * 100 / total)) : 0;
      }
    }
  } else if (shut) {
    if (!open || got != dir.file[dir.count].size) why = "short";
    else {
      at += (got + 3) & ~3u;
      dir.count++;
      open = false;
      n = got;
    }
  } else {  // char_end
    if (open || !dir.count) why = "short";
    else {
      dir.magic = MAGIC;
      const uint8_t *d = (const uint8_t *)&dir;  // the mark last: half a folder is none
      if (!flash.write(4, d + 4, sizeof dir - 4) || !flash.write(0, d, 4)) why = "flash";
    }
    stop();
    turn++;
  }
  const int r = why ? snprintf(out, cap, "{\"ack\":\"%s\",\"ok\":false,\"n\":0,\"error\":\"%s\"}\n", cmd, why)
                    : snprintf(out, cap, "{\"ack\":\"%s\",\"ok\":true,\"n\":%u}\n", cmd, unsigned(n));
  return r > 0 && size_t(r) < cap ? r : 0;
}

static const char *const MOOD_NAME[MOODS] = {"sleep", "idle", "busy", "attention", "celebrate", "dizzy", "heart"};

static bool colour(Scan &j, uint16_t &to) {
  char s[10];
  bool cut;
  if (!j.text(s, sizeof s, cut)) return false;
  if (*s == '#' && strlen(s) == 7) to = draw::C(uint32_t(strtoul(s + 1, nullptr, 16)));
  return true;
}
// The value of one mood: a file, a list of them, or {"frames":[words],"delay":ms}.
static bool mood_read(Scan &j, const PackDir &dir, Character &c, int m) {
  auto add = [&] {
    char s[32];
    bool cut;
    if (!j.text(s, sizeof s, cut)) return false;
    for (uint32_t i = 0; i < dir.count && !cut; i++)
      if (!strcmp(dir.file[i].name, s) && c.n[m] < TURNS) { c.file[m][c.n[m]++] = uint8_t(i); break; }
    return true;
  };
  auto list = [&](auto one) {
    if (!j.eat('[')) return false;
    if (j.eat(']')) return true;
    do if (!one()) return false;
    while (j.eat(','));
    return j.eat(']');
  };
  j.space();
  if (j.p < j.end && *j.p == '"') return add();
  if (j.p < j.end && *j.p == '[') return list(add);
  size_t used = 0;
  if (!each(j.p, size_t(j.end - j.p), [&](const char *k, Scan &s) {
        if (!strcmp(k, "delay")) { s.count(c.delay); return true; }
        if (strcmp(k, "frames") || !s.eat('[')) return false;
        if (s.eat(']')) return true;
        do {
          char spare[20];
          bool cut;
          char *to = c.n[m] < WORDS ? c.words[m][c.n[m]] : spare;
          if (!s.text(to, 20, cut)) return false;
          if (to != spare) c.n[m]++;
        } while (s.eat(','));
        return s.eat(']');
      }, &used))
    return false;
  j.p += used;
  return true;
}
bool character_read(const char *json, size_t len, const PackDir &dir, Character &c) {
  c = {};
  c.bg = draw::C(0), c.body = c.fg = draw::C(0xffffff), c.dim = draw::C(0x808080);
  c.delay = 200;
  snprintf(c.name, sizeof c.name, "%.31s", dir.name);
  const bool whole = each(json, len, [&](const char *k, Scan &j) {
    bool cut;
    if (!strcmp(k, "name")) return j.text(c.name, sizeof c.name, cut);
    if (!strcmp(k, "mode")) {
      char s[8];
      if (!j.text(s, sizeof s, cut)) return false;
      c.text = !strcmp(s, "text");
      return true;
    }
    size_t used = 0;
    bool ok = false;
    if (!strcmp(k, "colors"))
      ok = each(j.p, size_t(j.end - j.p), [&](const char *w, Scan &s) {
        uint16_t *to = !strcmp(w, "body") ? &c.body : !strcmp(w, "bg") ? &c.bg : !strcmp(w, "text") ? &c.fg : !strcmp(w, "textDim") ? &c.dim : nullptr;
        return to && colour(s, *to);
      }, &used);
    else if (!strcmp(k, "states"))
      ok = each(j.p, size_t(j.end - j.p), [&](const char *w, Scan &s) {
        for (int m = 0; m < MOODS; m++)
          if (!strcmp(w, MOOD_NAME[m])) return mood_read(s, dir, c, m);
        return false;
      }, &used);
    if (ok) j.p += used;
    return ok;
  });
  for (int m = 0; m < MOODS; m++)
    if (whole && c.n[m]) return true;
  return false;
}

void Player::look() {
  there = false;
  mood = Mood::Count;
  face = PackFace();
  bytes = {};
  if (!pack.load(dir)) return;
  for (uint32_t i = 0; i < dir.count; i++) {
    const PackFile &f = dir.file[i];
    if (strcmp(f.name, "manifest.json") || f.size > 16 * 1024) continue;
    std::vector<char> json(f.size);
    there = flash.read(f.at, json.data(), f.size) && character_read(json.data(), f.size, dir, ch);
  }
}
void Player::start() {  // the file at `at` of this mood
  face.px = nullptr;
  canvas.clear();  // nothing of the one before
  shown = wait = 0;
  const int m = int(mood);
  if (ch.text || at >= ch.n[m]) return;
  const PackFile &f = dir.file[ch.file[m][at]];
  if (f.size > PLAYABLE) return;
  bytes.resize(f.size);
  if (!flash.read(f.at, bytes.data(), f.size) || !gif.open(bytes.data(), bytes.size(), ch.bg)) return;
  canvas.assign(size_t(gif.w) * gif.h, ch.bg);
}
const PackFace &Player::tick(Mood m, float dt) {
  if (seen != pack.turn) seen = pack.turn, look();
  const int coming = pack.coming;
  if (coming >= 0 || !there) {
    face = PackFace();
    face.coming = coming;
    return face;
  }
  face.body = ch.body, face.bg = ch.bg, face.fg = ch.fg, face.dim = ch.dim;
  if (m != mood) {
    mood = m, at = 0;
    start();
  }
  shown += dt, wait -= dt;
  const int i = int(mood);
  if (ch.text) {
    face.words = ch.n[i] ? ch.words[i][int(shown * 1000 / std::max(40, ch.delay)) % ch.n[i]] : nullptr;
    return face;
  }
  face.words = nullptr;
  if (ch.n[i] > 1 && shown >= 5) {  // the next of them
    at = (at + 1) % ch.n[i];
    start();
  }
  if (wait > 0 || canvas.empty() || !gif.w) return face;
  int ms;
  if (!gif.frame(canvas.data(), ms)) {  // round again
    gif.rewind();
    if (!gif.frame(canvas.data(), ms)) { face.px = nullptr; gif.w = 0; return face; }
  }
  wait = ms / 1000.f;
  face.px = canvas.data(), face.w = gif.w, face.h = gif.h;
  return face;
}
