#include "brain.h"
#include "game.h"
#include "json.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <strings.h>

static bool host_ok(const char *h) {
  if (!*h || *h == '-' || *h == '.') return false;
  for (; *h; h++) if (!isalnum((unsigned char)*h) && *h != '.' && *h != '-') return false;
  return true;
}
static bool token_ok(const char *t) {  // goes into a header as it is
  const size_t n = strlen(t);
  for (; *t; t++) if (!isalnum((unsigned char)*t) && !strchr("-_.~+/=", *t)) return false;
  return n >= 16;
}
bool valid(const Brain &b) {
  return b.version == 1 && b.tls <= 1 && b.port && memchr(b.host, 0, sizeof b.host) && memchr(b.token, 0, sizeof b.token) &&
         host_ok(b.host) && (!*b.token || token_ok(b.token));
}

bool parse_brain(const char *p, Brain &b) {
  Brain n;
  while (*p == ' ') p++;
  if (!strncasecmp(p, "https://", 8)) n.tls = 1, n.port = 443, p += 8;
  else if (!strncasecmp(p, "http://", 7)) p += 7;
  const size_t h = strcspn(p, ":/ ");
  if (h >= sizeof n.host) return false;
  memcpy(n.host, p, h);
  p += h;
  if (*p == ':') {
    char *end;
    if (!isdigit((unsigned char)p[1])) return false;
    const long v = strtol(p + 1, &end, 10);
    if (v < 1 || v > 65535) return false;
    n.port = uint16_t(v);
    p = end;
  }
  if (*p == '/') p++;
  while (*p == ' ') p++;
  if (*p || !host_ok(n.host)) return false;
  b = n;
  return true;
}

bool brain_url(const Brain &b, char *out, size_t cap) {
  const bool usual = b.port == (b.tls ? 443 : 80);
  const int n = !*b.host ? snprintf(out, cap, "%s", "")
              : usual    ? snprintf(out, cap, "%s%s", b.tls ? "https://" : "", b.host)
                         : snprintf(out, cap, "%s%s:%u", b.tls ? "https://" : "", b.host, unsigned(b.port));
  return n >= 0 && size_t(n) < cap;
}

bool desk_code(const char *p, char out[10]) {
  int n = 0;
  for (; *p; p++) {
    if (*p == ' ' || *p == '-') continue;
    if (!isalnum((unsigned char)*p) || n == 9) return false;
    if (n == 4) out[n++] = '-';
    out[n++] = char(toupper((unsigned char)*p));
  }
  out[n < 9 ? 0 : 9] = 0;
  return n == 9;
}

namespace {
void trim(char *t) {
  char *p = t;
  while (*p && isspace((unsigned char)*p)) p++;
  size_t n = strlen(p);
  while (n && isspace((unsigned char)p[n - 1])) n--;
  memmove(t, p, n);
  t[n] = 0;
}
}  // namespace

bool found_reply(const char *p, size_t len, const char *host, Brain &b, char code[10]) {
  char t[32] = {}, c[10];
  Brain n;
  if (len >= sizeof t || strlen(host) >= sizeof n.host || !host_ok(host)) return false;
  memcpy(t, p, len);
  if (strncmp(t, "petstick!1 ", 11) || !isdigit((unsigned char)t[11])) return false;
  char *end;
  const long port = strtol(t + 11, &end, 10);
  if (port < 1 || port > 65535 || *end != ' ' || strlen(end + 1) != 9 || !desk_code(end + 1, c)) return false;
  strcpy(n.host, host);
  n.port = uint16_t(port);
  b = n;
  memcpy(code, c, sizeof c);
  return true;
}

bool pair_reply(const char *json, size_t len, Brain &b) {
  char token[sizeof b.token] = {};
  bool cut = false;
  const bool ok = each(json, len, [&](const char *k, Scan &s) { return !strcmp(k, "token") && s.text(token, sizeof token, cut); });
  if (!ok || cut || !token_ok(token)) return false;
  memcpy(b.token, token, sizeof token);
  return true;
}

Frame read_frame(const char *p, size_t len, Mail &m, bool cut_off) {
  char type[12] = {};
  bool id = false, text = false, long_ = false, cut = false;
  m.id[0] = m.text[0] = 0;
  const bool whole = each(p, len, [&](const char *k, Scan &s) {
    if (!strcmp(k, "type")) return s.text(type, sizeof type, cut);
    if (!strcmp(k, "id")) return id = s.text(m.id, sizeof m.id, cut) && !cut && *m.id;
    if (!strcmp(k, "text")) {
      const char *at = s.p;
      if (s.text(m.text, sizeof m.text, long_)) return text = true;
      if (cut_off) return text = long_ = true, false;  // it goes on after the buffer
      s.p = at;
    }
    return false;
  });
  if (whole && !strcmp(type, "ping")) return Frame::Ping;
  // The brain puts "type" last: in a frame that is cut short, id and text together are enough
  if (!id || !text || (*type ? strcmp(type, "text") != 0 : whole)) return Frame::Other;
  for (char *c = m.id; *c; c++) if (!isalnum((unsigned char)*c) && *c != '-' && *c != '_') return Frame::Other;  // goes back as it came
  trim(m.text);
  if (!strcmp(m.text, "/stackchan")) return Frame::Visit;
  if (!*m.text) strcpy(m.text, "...");  // only pictures in it
  else if (long_) strcpy(m.text + std::min(strlen(m.text), sizeof m.text - 4), "...");
  return Frame::Text;
}

int event_json(int moment, long ago, char *out, size_t cap) {
  static const char *const NAME[] = {"hatched", "grew", "sailed", "returned", "found", "misses_you", "wed", "baby", "party", "space"};
  static_assert(sizeof NAME / sizeof *NAME == int(Moment::Count));
  if (moment < 0 || moment >= int(Moment::Count)) return 0;
  const int n = snprintf(out, cap, "{\"type\":\"event\",\"event\":\"pet_%s\",\"data\":{\"ago\":%ld}}", NAME[moment], ago < 0 ? 0 : ago);
  return n > 0 && size_t(n) < cap ? n : 0;
}

int back_off(int s) { return s < 1 ? 1 : s >= 15 ? 30 : s * 2; }

// ---- pages: words kept whole where they fit

static const char *next_line(const char *p, int &n) {  // its length in n, and where the next one starts
  int last = -1;
  for (n = 0; p[n] && p[n] != '\n'; n++) {
    if (p[n] == ' ') last = n;
    if (n == COLS) {
      if (last < 0) return p + n;
      n = last;
      break;
    }
  }
  const char *q = p + n;
  if (*q == '\n') return q + 1;
  while (*q == ' ') q++;
  return q;
}
bool line(const char *p, int page, int row, char out[COLS + 1]) {
  int n = 0;
  out[0] = 0;
  if (page < 0 || row < 0 || row >= LINES) return false;
  for (int i = page * LINES + row; *p; i--) {
    const char *q = next_line(p, n);
    if (!i) { memcpy(out, p, n); out[n] = 0; return true; }
    p = q;
  }
  return false;
}
int pages(const char *p) {
  int rows = 0, n;
  while (*p) p = next_line(p, n), rows++;
  return rows ? (rows + LINES - 1) / LINES : 1;
}

bool valid(const Box &b) {
  bool ok = b.version == 1 && b.n <= 4;
  for (const char *t : b.text) ok = ok && memchr(t, 0, MAIL);
  return ok;
}
void pop_mail(Box &b) {
  if (!b.n) return;
  memmove(b.text[0], b.text[1], 3 * MAIL);
  b.n--;
}
void put_mail(Box &b, const char *text, bool reading) {
  if (b.n == 4 && reading) memmove(b.text[1], b.text[2], 2 * MAIL), b.n--;
  else if (b.n == 4) pop_mail(b);
  snprintf(b.text[b.n++], MAIL, "%s", text);
}
