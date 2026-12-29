#include "claude.h"
#include "json.h"
#include <cstdio>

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
    n = snprintf(out, cap, "{\"ack\":\"status\",\"ok\":true,\"n\":0,\"data\":{\"name\":\"%s\",\"sec\":true,\"bat\":{\"pct\":%d,\"usb\":%s},\"sys\":{\"up\":%u,\"heap\":%u}}}\n",
                 me.name, me.battery, me.usb ? "true" : "false", me.up, me.heap);
  else if (!strcmp(s.cmd, "name") || !strcmp(s.cmd, "owner") || !strcmp(s.cmd, "unpair"))
    n = snprintf(out, cap, "{\"ack\":\"%s\",\"ok\":true,\"n\":0}\n", s.cmd);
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
