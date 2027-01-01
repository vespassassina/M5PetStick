#include "claude.h"
#include "json.h"
#include <cstdio>

namespace {
// Goes back out inside quotes: no quote, backslash or control sign.
void bare(char *s) {
  char *to = s;
  for (; *s; s++) if (*s != '"' && *s != '\\' && (unsigned char)*s >= 32) *to++ = *s;
  *to = 0;
}
bool words(Scan &j, char *out, size_t cap) {
  bool cut = false;
  return j.text(out, cap, cut);
}
bool prompt(Scan &j, Ask &a) {
  if (!j.eat('{')) return false;
  if (j.eat('}')) return true;
  bool whole = true;  // the id
  do {
    char key[8];
    bool cut = false;
    if (!j.text(key, sizeof key, cut) || !j.eat(':')) return false;
    if (!strcmp(key, "id")) {
      if (!j.text(a.id, sizeof a.id, cut)) return false;
      whole = !cut && !strpbrk(a.id, "\"\\\n");
    } else if (!strcmp(key, "tool")) {
      if (!words(j, a.tool, sizeof a.tool)) return false;
    } else if (!strcmp(key, "hint")) {
      if (!j.text(a.hint, sizeof a.hint, a.cut)) return false;
    } else if (!j.skip()) return false;
  } while (j.eat(','));
  if (!whole) a.id[0] = 0;
  return j.eat('}');
}
bool lines(Scan &j, Said &s) {
  if (!j.eat('[')) return false;
  if (j.eat(']')) return true;
  do {
    if (s.lines < CLAUDE_LINES) {
      if (!words(j, s.entries[s.lines], sizeof s.entries[0])) return false;
      s.lines++;
    } else if (!j.skip()) return false;
  } while (j.eat(','));
  return j.eat(']');
}
}  // namespace

bool claude_line(const char *p, size_t len, Said &s) {
  s = Said();
  int got = 0;
  size_t used = 0;
  const bool whole = each(p, len, [&](const char *k, Scan &j) {
    const int which = !strcmp(k, "total") ? 1 : !strcmp(k, "running") ? 2 : !strcmp(k, "waiting") ? 4 : 0;
    if (which) {
      if (!j.count(which == 1 ? s.total : which == 2 ? s.running : s.waiting)) return false;
      got |= which;
      return true;
    }
    if (!strcmp(k, "prompt")) {
      if (prompt(j, s.ask)) return true;
      s.ask = Ask();
      return false;
    }
    if (!strcmp(k, "entries")) return lines(j, s);
    if (!strcmp(k, "msg")) return words(j, s.msg, sizeof s.msg);
    if (!strcmp(k, "tokens")) return j.number(s.tokens);
    if (!strcmp(k, "tokens_today")) return j.number(s.today);
    if (!strcmp(k, "time")) {
      long long at = 0, off = 0;
      if (!j.eat('[') || !j.number(at) || !j.eat(',') || !j.number(off) || !j.eat(']')) return false;
      s.time = at;
      s.tz = int(off);
      return true;
    }
    if (!strcmp(k, "name")) {
      if (!words(j, s.name, sizeof s.name)) return false;
      bare(s.name);
      return true;
    }
    bool cut = false;
    if (strcmp(k, "cmd") || !j.text(s.cmd, sizeof s.cmd, cut)) return false;
    if (cut) s.cmd[0] = 0;
    return true;
  }, &used);
  while (used < len && isspace((unsigned char)p[used])) used++;
  s.beat = got == 7;
  return whole && used == len;
}

int claude_answer(const Said &s, const Self &me, char *out, size_t cap) {
  int n = 0;
  if (!strcmp(s.cmd, "status"))
    n = snprintf(out, cap,
                 "{\"ack\":\"status\",\"ok\":true,\"n\":0,\"data\":{\"name\":\"%s\",\"owner\":\"%s\",\"sec\":true,"
                 "\"bat\":{\"pct\":%d,\"mV\":%d,\"mA\":%d,\"usb\":%s},\"sys\":{\"up\":%u,\"heap\":%u},"
                 "\"stats\":{\"appr\":%d,\"deny\":%d,\"vel\":%d,\"nap\":%d,\"lvl\":%d}}}\n",
                 me.name, me.owner, me.battery, me.mv, me.ma, me.usb ? "true" : "false", me.up, me.heap, me.appr, me.deny, me.vel, me.nap, me.lvl);
  else if (!strcmp(s.cmd, "name") || !strcmp(s.cmd, "owner") || !strcmp(s.cmd, "unpair"))
    n = snprintf(out, cap, "{\"ack\":\"%s\",\"ok\":true,\"n\":0}\n", s.cmd);
  return n > 0 && size_t(n) < cap ? n : 0;
}

int claude_decide(const char *id, bool allow, char *out, size_t cap) {
  if (!*id) return 0;
  const int n = snprintf(out, cap, "{\"cmd\":\"permission\",\"id\":\"%s\",\"decision\":\"%s\"}\n", id, allow ? "once" : "deny");
  return n > 0 && size_t(n) < cap ? n : 0;
}

Claude follow(Watch &w, const Said &last, double age, double now) {
  if (age < 0 || age > 30) {
    w = Watch();
    return Claude::Off;
  }
  if (w.on && last.running < w.running && last.waiting <= w.waiting) w.done = now;
  w.on = true;
  w.running = last.running;
  w.waiting = last.waiting;
  return w.waiting ? Claude::Waiting : now - w.done < 8 ? Claude::Done : w.running ? Claude::Working : Claude::Idle;
}
