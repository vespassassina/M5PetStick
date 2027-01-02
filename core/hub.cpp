#include "hub.h"
#include "life.h"
#include "emote.h"
#include "json.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace {
const char *const NAMES[SPECIES] = {"Pip", "Ember", "Bubble", "Clover", "Plum", "Pebble", "Buzz", "Mochi"};
const char *const STAGES[] = {"baby", "toddler", "pupil", "teen", "grown", "elder"};
static const char *const BUILDS[] = {"plain", "chubby", "slim", "athletic"};  // as `Build`
const char *const WHAT[int(Tale::Count)] = {"petted", "fed", "played", "stuffed", "refused", "shaken", "woke", "friend", "place", "present"};
const char *const PLAIN[int(Tale::Count)] = {"a cuddle", "something to eat", "playtime", "too full", "no thanks", "all shaken", "good morning", "a friend came", "home again", "a present"};
const char *const WILDS[] = {"reef", "volcano", "jungle", "ice"};
const char *const TOWNS[CITIES] = {"paris", "rome", "newyork", "london", "tokyo", "cairo", "rio", "sydney"};

const char *place_name(uint8_t p) {
  if (p < NOWHERE) return WILDS[p];
  if (p >= CITY && p < CITY + CITIES) return TOWNS[p - CITY];
  if (p >= 20 && p < 20 + journey::PLACES) return journey::place_def(p - 20).id;
  return "";
}

// Full: the oldest of the commonest kind goes, so a day of cuddles does not push out a trip.
void thin(Diary &d) {
  int many[int(Tale::Count)] = {}, most = 0;
  for (int i = 0; i < d.count; i++) most = std::max(most, ++many[d.e[i].kind]);
  for (int i = 0; i < d.count; i++)
    if (many[d.e[i].kind] == most) return diary_got(d, d.e[i].n);
}

bool note(Diary &d, Tells &t, Tale k, uint32_t now, const char *line, uint8_t place = NOWHERE) {
  uint32_t &last = t.last[int(k)];
  if (last && now + 1 - last < uint32_t(TALE_EVERY)) return false;
  last = now + 1;
  if (d.count == TALES) thin(d);
  Entry &e = d.e[d.count++];
  e = {d.next++, now, uint8_t(k), place, {}};
  snprintf(e.line, sizeof e.line, "%s", line && *line ? line : PLAIN[int(k)]);
  return true;
}

// Adds to a buffer; false once it does not fit.
struct Out {
  char *p;
  size_t cap, n = 0;
  bool ok = true;
  template <class... A> void add(const char *f, A... a) {
    if (!ok) return;
    const int k = snprintf(p + n, cap - n, f, a...);
    if (k < 0 || size_t(k) >= cap - n) ok = false;
    else n += size_t(k);
  }
  void text(const char *s) {
    if (ok && json_text(s, p + n, cap - n)) n += strlen(p + n);
    else ok = false;
  }
  int done() const { return ok ? int(n) : 0; }
};

bool whole(Scan &s, uint32_t &out) {
  s.space();
  if (s.p == s.end || !isdigit((unsigned char)*s.p)) return false;
  uint64_t v = 0;
  for (; s.p < s.end && isdigit((unsigned char)*s.p); s.p++) if (v <= 0xFFFFFFFFu) v = v * 10 + unsigned(*s.p - '0');
  if (v > 0xFFFFFFFFu) return false;
  out = uint32_t(v);
  return true;
}

int nibble(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
}  // namespace

bool valid(const Diary &d) {
  if (d.version != 1 || d.count > TALES) return false;
  for (int i = 0; i < d.count; i++) if (d.e[i].kind >= uint8_t(Tale::Count) || !memchr(d.e[i].line, 0, sizeof d.e[i].line)) return false;
  return true;
}

bool diary_watch(Diary &d, Tells &t, Game &g, uint32_t now) {
  bool grew = false;
  const uint16_t bits = g.news;
  g.news = 0;
  auto had = [&](Event e) -> bool { return bits >> int(e) & 1; };
  const struct { Tale k; bool yes; } FROM[] = {
      {Tale::Petted, had(Event::Petted)}, {Tale::Fed, had(Event::Fed) || had(Event::Snack) || had(Event::Loved) || had(Event::Yuck)}, {Tale::Played, had(Event::Toy) || had(Event::Fetched)},
      {Tale::Stuffed, had(Event::Stuffed)}, {Tale::Refused, had(Event::Refused)}, {Tale::Shaken, had(Event::Shaken)}};
  for (const auto &f : FROM) if (f.yes) grew |= note(d, t, f.k, now, g.says);

  const bool away = g.trip > 0, company = g.guest > 0, on_j = journey::active(g);
  if (g.presented) grew |= note(d, t, Tale::Present, now, nullptr);  // even just after a start
  g.presented = false;
  if (t.seen) {
    char line[SAYS + 1];
    if (t.asleep && !g.asleep) grew |= note(d, t, Tale::Woke, now, nullptr);
    if (!t.company && company) {
      if (g.who == NOBODY) snprintf(line, sizeof line, "the robot came");
      else snprintf(line, sizeof line, "%s came", NAMES[g.who / COATS % SPECIES]);
      grew |= note(d, t, Tale::Friend, now, line);
    }
    if (t.away && !away && !g.early && *place_name(g.place)) {
      snprintf(line, sizeof line, "back from %s", place_name(g.place));
      grew |= note(d, t, Tale::Place, now, line, g.place);
    }
    if (t.on_journey && !on_j) {
      const uint8_t jp = uint8_t(20 + (t.journey_place % journey::PLACES));
      snprintf(line, sizeof line, "back from %s", place_name(jp));
      grew |= note(d, t, Tale::Place, now, line, jp);
    }
  }
  t.seen = true;
  t.asleep = g.asleep;
  t.away = away;
  t.company = company;
  t.on_journey = on_j;
  if (on_j) t.journey_place = g.journey.place;
  return grew;
}

void diary_got(Diary &d, uint32_t n) {
  for (int i = 0; i < d.count; i++)
    if (d.e[i].n == n) {
      memmove(d.e + i, d.e + i + 1, sizeof(Entry) * size_t(d.count - i - 1));
      d.count--;
      return;
    }
}

int news_json(const Diary &d, uint32_t now, char *out, size_t cap) {
  if (!d.count) return 0;
  const Entry &e = d.e[0];
  Out o{out, cap};
  o.add("{\"type\":\"news\",\"n\":%lu,\"what\":\"%s\",\"line\":", (unsigned long)e.n, WHAT[e.kind]);
  o.text(e.line);
  o.add(",\"ago\":%lu", (unsigned long)(e.at && now >= e.at ? now - e.at : 0));
  if (*place_name(e.place)) o.add(",\"place\":\"%s\"", place_name(e.place));
  o.add("%s", "}");
  return o.done();
}

// Four bytes a twig: which, how strong, since when and from what. Words are the server's own.
int tree_json(const Game &g, char *out, size_t cap) {
  if (g.screen == Screen::Eggs || g.screen == Screen::Hatch || g.l.nobody) return 0;
  Out o{out, cap};
  o.add("{\"type\":\"tree\",\"id\":%lu,\"day\":%d,\"data\":\"", (unsigned long)g.id, int(std::min<int64_t>(0x3fff, g.life / 86400 + 1)));
  for (int i = 0; i < g.tree.n; i++) {
    const tree::Twig &t = g.tree.twig[i];
    if (t.day()) o.add("%02x%02x%04x", unsigned(t.thing), unsigned(uint8_t(t.s)), unsigned(t.when));
  }
  o.add("%s", "\"}");
  return o.done();
}

int pet_json(const Game &g, const Stick &k, char *out, size_t cap) {
  if (g.screen == Screen::Eggs || g.screen == Screen::Hatch || g.l.nobody) return 0;
  const Settings &s = *k.s;
  Out o{out, cap};
  o.add("{\"type\":\"pet\",\"gen\":%d,\"name\":\"%s\",\"stage\":\"%s\"", int(g.l.pasts), NAMES[g.species % SPECIES], STAGES[g.l.stage % 6]);
  o.add(",\"build\":\"%s\"", BUILDS[int(build(g))]);
  o.add(",\"doing\":\"%s\"", g.asleep ? "asleep" : journey::active(g) ? "on holiday" : g.trip > 0 ? "at sea" : g.inside ? "at home" : "out");
  o.add(",\"has\":%lu,\"kin\":%d,\"critters\":%u,\"wishes\":%u,\"shiny\":%s,\"evo\":\"%s\"",
        (unsigned long)grown_into(g), int(kin(g)), unsigned(g.critters), unsigned(g.wishes),
        is_shiny(g.id) ? "true" : "false", evo_name(evolution_form(g)));
  static const char *const MOODS[] = {"fine", "hungry", "tired", "angry", "sad", "lonely", "bored"};  // as `Feeling` counts them
  o.add(",\"hunger\":%d,\"tired\":%d,\"bored\":%d,\"cuddle\":%d,\"lonely\":%d,\"bond\":%d,\"mood\":\"%s\"",
        int(g.hunger + .5f), int(g.energy + .5f), int(g.fun + .5f), int(g.love + .5f), int(g.lonely + .5f), int(g.bond + .5f), MOODS[int(feeling(g))]);
  o.add(",\"battery\":%d,\"fw\":", k.battery);
  o.text(k.fw);
  o.add(",\"bright\":%d,\"sound\":%d,\"sleep\":%d,\"claude\":%d,\"weather\":%d,\"clock\":%d,\"moods\":%d,\"names\":%d", int(s.bright), int(s.sound), int(s.sleep), int(s.claude), int(s.weather), int(s.clock), int(s.moods), int(s.names));
  o.add("%s", ",\"town\":");
  o.text(s.place);
  o.add(",\"located\":%d", int(s.located));
  if (g.id) o.add(",\"id\":%lu", (unsigned long)g.id);
  if (k.cfg_age >= 0) o.add(",\"cfg_age\":%ld", k.cfg_age);
  o.add("%s", "}");
  return o.done();
}

bool read_hub(const char *p, size_t len, HubMsg &m) {
  m = HubMsg{};
  char type[8] = {}, act_s[12] = {}, sfx_s[12] = {}, cmd_s[12] = {};
  bool cut = false, has_save = false, has_seq = false, has_n = false, has_v = false, bad_act = false, has_px = false, has_seed = false, has_kin = false, has_tune = false;
  uint32_t seq = 0, n = 0, v = 0, save = 0, bright = 0, sound = 0, sleep = 0, claude = 0, weather = 0, clock = 0, moods = 0, names = 0, emo = 0, mk = 0, mw = 0, mh = 0, pseed = 0, pwall = 0, pfloor = 0, pacc = 0, pby = 0, carg = 0, vkin = 0;
  const bool ok = each(p, len, [&](const char *k, Scan &s) {
    if (!strcmp(k, "type")) return s.text(type, sizeof type, cut);
    if (!strcmp(k, "seq")) return has_seq = whole(s, seq);
    if (!strcmp(k, "n")) return has_n = whole(s, n);
    if (!strcmp(k, "v")) return has_v = whole(s, v);
    if (!strcmp(k, "save")) return has_save = whole(s, save);
    if (!strcmp(k, "k")) { if (!whole(s, mk) || mk > 3) return false; m.made_k = uint8_t(mk); return true; }
    if (!strcmp(k, "w")) { if (!whole(s, mw) || mw > 24) return false; m.made_w = uint8_t(mw); return true; }
    if (!strcmp(k, "h")) { if (!whole(s, mh) || mh > 24) return false; m.made_h = uint8_t(mh); return true; }
    if (!strcmp(k, "seed")) { if (!whole(s, pseed)) return false; m.place_seed = pseed; has_seed = true; return true; }
    if (!strcmp(k, "wall")) { if (!whole(s, pwall)) return false; m.place_wall = uint16_t(pwall); return true; }
    if (!strcmp(k, "floor")) { if (!whole(s, pfloor)) return false; m.place_floor = uint16_t(pfloor); return true; }
    if (!strcmp(k, "acc")) { if (!whole(s, pacc)) return false; m.place_acc = uint16_t(pacc); return true; }
    if (!strcmp(k, "by")) { if (!whole(s, pby) || pby > 1) { bad_act = true; return false; } m.place_by = uint8_t(pby); return true; }
    if (!strcmp(k, "name")) return s.text(m.place_name, sizeof m.place_name, cut);
    if (!strcmp(k, "text")) return s.text(m.card_text, sizeof m.card_text, cut);
    if (!strcmp(k, "tune")) {
      static_assert(TUNE_TEXT <= SAVE_SIZE, "a tune fits where a save does");
      has_tune = s.text(reinterpret_cast<char *>(m.data), TUNE_TEXT, cut) && !cut;
      return has_tune;
    }
    if (!strcmp(k, "town")) {
      m.has_town = s.text(reinterpret_cast<char *>(m.data), sizeof Settings::place, cut) && !cut;
      return m.has_town;
    }
    if (!strcmp(k, "cmd")) return s.text(cmd_s, sizeof cmd_s, cut);
    if (!strcmp(k, "arg")) { if (!whole(s, carg)) return false; m.ctrl_arg = carg; return true; }
    if (!strcmp(k, "kin")) { if (!whole(s, vkin) || vkin >= uint32_t(SPECIES * COATS)) { bad_act = true; return false; } m.visit_kin = uint8_t(vkin); has_kin = true; return true; }
    if (!strcmp(k, "px")) {
      if (!s.eat('"')) return false;
      size_t c = 0;
      for (; s.p < s.end && *s.p != '"'; s.p++, c++) {
        if (*s.p < '0' || *s.p > '7' || c >= sizeof m.made_px) return false;
        m.made_px[c] = uint8_t(*s.p - '0');
      }
      if (!s.eat('"') || c == 0) return false;
      has_px = true;
      return true;
    }
    if (!strcmp(k, "do")) return s.text(act_s, sizeof act_s, cut);
    if (!strcmp(k, "emote")) { if (!whole(s, emo) || emo >= uint32_t(Emote::Count)) { bad_act = true; return false; } m.emote = uint8_t(emo); return true; }
    if (!strcmp(k, "say")) return s.text(m.say, sizeof m.say, cut);
    if (!strcmp(k, "sfx")) return s.text(sfx_s, sizeof sfx_s, cut);
    if (!strcmp(k, "bright")) { if (!whole(s, bright)) return false; m.bright = int(bright % 1000); return true; }
    if (!strcmp(k, "sound")) { if (!whole(s, sound)) return false; m.sound = int(sound % 1000); return true; }
    if (!strcmp(k, "sleep")) { if (!whole(s, sleep)) return false; m.sleep = int(sleep % 1000); return true; }
    if (!strcmp(k, "claude")) { if (!whole(s, claude)) return false; m.claude = int(claude % 1000); return true; }
    if (!strcmp(k, "weather")) { if (!whole(s, weather)) return false; m.weather = int(weather % 1000); return true; }
    if (!strcmp(k, "clock")) { if (!whole(s, clock)) return false; m.clock = int(clock % 1000); return true; }
    if (!strcmp(k, "moods")) { if (!whole(s, moods)) return false; m.moods = int(moods % 1000); return true; }
    if (!strcmp(k, "names")) { if (!whole(s, names)) return false; m.names = int(names % 1000); return true; }
    if (!strcmp(k, "data")) {
      if (!s.eat('"')) return false;
      size_t c = 0;
      for (; s.p < s.end && *s.p != '"'; s.p++, c++) {
        const int x = nibble(*s.p);
        if (x < 0 || c / 2 >= SAVE_SIZE) return false;
        m.data[c / 2] = uint8_t(c & 1 ? m.data[c / 2] | x : x << 4);
      }
      if (!s.eat('"') || c < 16 || c & 1) return false;
      m.len = c / 2;
      return true;
    }
    return false;
  });
  if (!ok || bad_act) return false;
  if (!strcmp(type, "hub") && has_v) m.kind = HubMsg::Hello;
  else if (!strcmp(type, "want") && has_save) m.kind = HubMsg::WantSave;
  else if (!strcmp(type, "want") && has_seq) { m.kind = HubMsg::WantShot; m.n = seq; }
  else if (!strcmp(type, "have") && has_seq) { m.kind = HubMsg::Have; m.n = seq; }
  else if (!strcmp(type, "got") && has_n) { m.kind = HubMsg::Got; m.n = n; }
  else if (!strcmp(type, "set")) m.kind = HubMsg::Set;
  else if (!strcmp(type, "come")) m.kind = HubMsg::Come;
  else if (!strcmp(type, "load") && m.len) m.kind = HubMsg::Load;
  else if (!strcmp(type, "act")) {
    static const char *const ACTS[] = {"", "none", "dance", "sit", "look", "home"};
    int a = -1;
    for (int i = 0; i < 6; i++) if (!strcmp(act_s, ACTS[i])) a = i;
    if (a < 0) return false;
    m.act = uint8_t(a > 1 ? a - 1 : 0);  // 0 none, 1 dance, 2 sit, 3 look, 4 home
    static const struct { const char *name; Sound s; } SFXS[] = {
        {"", Sound::None}, {"none", Sound::None}, {"happy", Sound::Happy}, {"chat", Sound::Chat},
        {"hello", Sound::Hello}, {"dance", Sound::Dance}, {"gift", Sound::Gift}, {"no", Sound::No}};
    int sf = -1;
    for (const auto &x : SFXS) if (!strcmp(sfx_s, x.name)) sf = int(x.s);
    if (sf < 0) return false;
    m.sfx = uint8_t(sf);
    m.kind = HubMsg::Act;
  } else if (!strcmp(type, "made") && has_px && m.made_k >= 1 && m.made_k <= 3 && m.made_w >= 4 && m.made_w <= 24 && m.made_h >= 4 && m.made_h <= 24) {
    m.kind = HubMsg::Made;
  } else if (!strcmp(type, "place") && has_seed && m.place_seed != 0) {
    m.kind = HubMsg::Place;
  } else if (!strcmp(type, "card") && m.card_text[0]) {
    m.kind = HubMsg::Card;
  } else if (!strcmp(type, "tune") && has_tune) {
    static Song s;
    const char *text = reinterpret_cast<const char *>(m.data);
    if (*text && !read_song(text, s)) return false;
    m.len = strlen(text);
    m.kind = HubMsg::Tune;
  } else if (!strcmp(type, "ctrl") && cmd_s[0]) {
    static const char *const CMDS[] = {"feed", "pet", "play", "dance", "activity", "place", "cave", "say", "stackchan", "ha", "sleep", "guitar"};
    for (int i = 0; i < 12; i++)
      if (!strcmp(cmd_s, CMDS[i])) { m.ctrl_cmd = uint8_t(i + 1); m.kind = HubMsg::Control; break; }
  } else if (!strcmp(type, "visit") && has_kin) {
    m.kind = HubMsg::Visit;
  }
  return m.kind != HubMsg::Other;
}

bool apply_visit(Game &g, const HubMsg &m) {
  if (m.kind != HubMsg::Visit || m.visit_kin >= SPECIES * COATS) return false;
  if (g.screen != Screen::Island || g.asleep || g.nap || g.trip > 0 || journey::active(g) || g.scene != Scene::None) return false;
  visit(g, false, Kin(m.visit_kin));
  if (m.place_name[0]) emote(g, Emote::Love, m.place_name);
  else emote(g, Emote::Love, "friend!");
  g.touched = true;
  return true;
}

void push_to_talk(Game &g, bool active) {
  if (g.talking == active) return;
  g.talking = active;
  g.talk_dirty = true;
  if (active) { g.front = true; g.sound = Sound::Chat; }
}

bool apply_ctrl(Game &g, const HubMsg &m, const Song *own) {
  if (m.kind != HubMsg::Control || m.ctrl_cmd == 0) return false;
  if (g.screen != Screen::Island || g.asleep || g.nap) return false;
  switch (m.ctrl_cmd) {
    case 1:  // feed
      g.hunger = std::max(0.f, g.hunger - 20.f); g.eat = 1.5f; g.sound = Sound::Eat; company(g, 10, 1); break;
    case 2:  // pet
      g.love = std::max(0.f, g.love - 18.f); g.heart = 2.f; g.sound = Sound::Happy; company(g, 30, 3); break;
    case 3:  // play
      g.fun = std::max(0.f, g.fun - 18.f); g.cheer = 2.f; g.sound = Sound::Happy; company(g, 20, 2); break;
    case 4:  // dance
      g.dance = 4.f; g.sound = Sound::Dance; break;
    case 5:  // activity
      activity::enter(g, uint8_t(m.ctrl_arg % activity::COUNT)); break;
    case 6:  // place
      place::enter(g, uint8_t(m.ctrl_arg % place::COUNT)); break;
    case 7:  // cave
      cave::enter(g, m.ctrl_arg ? m.ctrl_arg : 1u); break;
    case 8:  // say
      emote(g, Emote::Star, m.say[0] ? m.say : "hi!"); break;
    case 9:  // stackchan
      g.invited = true; break;
    case 10: // ha (Home Assistant)
      emote(g, Emote::Idea, m.say[0] ? m.say : "home!"); break;
    case 11:  // sleep: a nap ends by itself below 20, so not before
      if (g.energy >= 20) g.nap = true;
      else emote(g, Emote::Question, "not tired");
      break;
    case 12:  // guitar
      if (stage(g) < Pupil) emote(g, Emote::Question, "too small");
      else if (g.stuffed > 0 || want(g) == Want::Rest) emote(g, Emote::Sweat, "too tired");
      else strike_up(g, own);
      break;
    default: return false;
  }
  g.touched = true;
  return true;
}

bool apply_card(Game &g, const HubMsg &m) {
  if (m.kind != HubMsg::Card || !m.card_text[0]) return false;
  strncpy(g.card_note, m.card_text, sizeof(g.card_note) - 1);
  g.card_note[sizeof(g.card_note) - 1] = 0;
  return true;
}

bool apply_place(Game &g, const HubMsg &m) {
  if (m.kind != HubMsg::Place || m.place_seed == 0) return false;
  g.custom_place.seed = m.place_seed;
  g.custom_place.wall = m.place_wall;
  g.custom_place.floor = m.place_floor;
  g.custom_place.accent = m.place_acc;
  g.custom_place.by = m.place_by;
  strncpy(g.custom_place.name, m.place_name, sizeof(g.custom_place.name) - 1);
  g.custom_place.name[sizeof(g.custom_place.name) - 1] = 0;
  // Launch immediately if awake and free on the island; cave::enter_custom guarantees solvability
  if (g.screen == Screen::Island && !g.asleep && !g.nap && g.trip <= 0 && !journey::active(g) && g.scene == Scene::None) {
    cave::enter_custom(g, g.custom_place.seed, g.custom_place.wall, g.custom_place.floor, g.custom_place.accent);
  }
  return true;
}

bool apply_made(Game &g, const HubMsg &m) {
  if (m.kind != HubMsg::Made) return false;
  g.made.kind = m.made_k;
  g.made.w = m.made_w;
  g.made.h = m.made_h;
  memcpy(g.made.px, m.made_px, sizeof g.made.px);
  g.made_dirty = true;
  g.heart = 2.f;
  return true;
}

bool apply_act(Game &g, const HubMsg &m) {
  if (m.kind != HubMsg::Act) return false;
  if (g.screen != Screen::Island || g.asleep || g.nap || g.trip > 0 || journey::active(g) || g.scene != Scene::None ||
      g.door > 0 || g.stuffed > 0 || g.casts > 0) return false;
  if (m.act == 1) g.dance = 3.5f;
  else if (m.act == 2) g.goal = g.x;
  else if (m.act == 3) g.front = true;
  else if (m.act == 4 && !g.inside) g.errand = Go::Door;
  if (m.emote || m.say[0]) emote(g, Emote(m.emote), m.say);
  if (m.sfx && g.sound == Sound::None) g.sound = Sound(m.sfx);
  return true;
}

bool apply_set(const HubMsg &m, Settings &s) {
  Settings was = s;
  if (m.bright >= 1 && m.bright <= 3) s.bright = uint8_t(m.bright);
  if (m.sound == 0 || m.sound == 1) s.sound = uint8_t(m.sound);
  if (m.sleep == 30 || m.sleep == 60 || m.sleep == 120) s.sleep = int16_t(m.sleep);
  if (m.claude == 0 || m.claude == 1) s.claude = int16_t(m.claude);
  if (m.weather == 0 || m.weather == 1) s.weather = uint8_t(m.weather);
  if (m.clock == 0 || m.clock == 1) s.clock = uint8_t(m.clock);
  if (m.moods == 0 || m.moods == 1) s.moods = uint8_t(m.moods);
  if (m.names == 0 || m.names == 1) s.names = uint8_t(m.names);
  if (m.has_town) {
    snprintf(s.place, sizeof s.place, "%.*s", int(sizeof s.place - 1), reinterpret_cast<const char *>(m.data));
    moved(s, was.place);
  }
  return strcmp(s.place, was.place) || s.bright != was.bright || s.sound != was.sound || s.sleep != was.sleep || s.claude != was.claude ||
         s.weather != was.weather || s.clock != was.clock || s.moods != was.moods || s.names != was.names;
}

int shot_json(const Shot &s, char *out, size_t cap) {
  Out o{out, cap};
  o.add("{\"type\":\"shot\",\"seq\":%lu,\"sum\":%lu,\"year\":%u,\"month\":%u,\"day\":%u,\"hour\":%u,\"minute\":%u,\"who\":%u}",
        (unsigned long)s.seq, (unsigned long)s.sum, unsigned(s.year), unsigned(s.month), unsigned(s.day), unsigned(s.hour), unsigned(s.minute), unsigned(s.who));
  return o.done();
}

size_t shot_chunk(uint32_t seq, uint32_t offset, const uint8_t *data, size_t n, uint8_t *out) {
  out[0] = 'P';
  for (int i = 0; i < 4; i++) { out[1 + i] = uint8_t(seq >> 8 * i); out[5 + i] = uint8_t(offset >> 8 * i); }
  memcpy(out + CHUNK_HEAD, data, n);
  return CHUNK_HEAD + n;
}

int save_json(const uint8_t *save, size_t n, char *out, size_t cap) {
  Out o{out, cap};
  o.add("%s", "{\"type\":\"save\",\"data\":\"");
  for (size_t i = 0; i < n; i++) o.add("%02x", unsigned(save[i]));
  o.add("%s", "\"}");
  return o.done();
}
