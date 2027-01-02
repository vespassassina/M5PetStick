// The loop: read the stick, move the island, draw it, sleep when nobody looks.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include "../core/outside.h"
#include "emote.h"
#include "board.h"
#include "claude.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "game.h"
#include "hub.h"
#include "esp_app_desc.h"
#include "net.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "photo.h"
#include "qr.h"
#include "roll.h"
#include "save.h"
#include "sense.h"
#include "voice.h"
#include "addons.h"
#include "beam.h"
#include "radar.h"
#include "voice_stream.h"
#include "radio.h"
#include "web.h"

static const char *TAG = "stick";
constexpr int64_t SEC = 1000000;

static Game g;
static Settings S;
static Brain B;
static Box box;
static Input in;
static int64_t now;                       // microseconds since the start, sleep included
static int64_t hand;                      // when somebody last touched it
static bool on_usb, news;                 // news: something came that he has not shown
static bool shown;                        // the sign that Claude waits, lit at least once
static Air air_home, air_town;
static int town_is = -1;
static int64_t sky_at = -24 * 3600 * SEC, try_at = -24 * 3600 * SEC, fresh_at = -24 * 3600 * SEC;

// ---- polaroids

static void take(uint16_t *fb) {  // a white flash, then the moment as it is
  // over 1 KB, malloc takes from PSRAM: internal RAM is for Bluetooth and Wi-Fi
  static uint16_t *const small = (uint16_t *)malloc(THUMB_W * THUMB_H * sizeof(uint16_t));
  const Snap who = g.shot;
  g.shot = Snap::None;
  std::fill(fb, fb + W * H, 0xffff);
  screen_show(fb);
  const Game p = pose(g);
  render(p, in, fb);
  Shot s = {};
  if (rtc_read()) { s.year = in.now.y; s.month = in.now.mo; s.day = in.now.d; s.hour = in.now.h; s.minute = in.now.mi; }
  s.who = uint8_t(who);
  s.kin = g.species;
  if (!roll_put(fb, s)) { if (who == Snap::You) g.sound = Sound::No; return; }
  if (small) thumb(fb, small);
  in.thumb = small;
  g.print_t = PRINT;
}
static void turn_page() {  // the album shows what g.page says
  static Shot s;
  static int page = -1, had = -1;
  if (g.screen != Screen::Album) { page = -1; in.photo = nullptr; return; }
  if (page == g.page && had == in.photos) return;
  page = g.page;
  had = in.photos;
  in.photo = roll_open(page, s);
  in.shot = &s;
}

// ---- storage

static bool get_blob(const char *space, void *out, size_t &len) {
  nvs_handle_t n;
  if (nvs_open(space, NVS_READONLY, &n) != ESP_OK) return false;
  const bool ok = nvs_get_blob(n, "s", out, &len) == ESP_OK;
  nvs_close(n);
  return ok;
}
static void set_blob(const char *space, const void *data, size_t len) {
  nvs_handle_t n;
  esp_err_t e = nvs_open(space, NVS_READWRITE, &n);
  if (e == ESP_OK) {
    e = nvs_set_blob(n, "s", data, len);
    if (e == ESP_OK) e = nvs_commit(n);
    nvs_close(n);
  }
  if (e != ESP_OK) ESP_LOGE(TAG, "%s not saved: %s", space, esp_err_to_name(e));
}
static void save() {
  if ((g.screen == Screen::Eggs || g.screen == Screen::Hatch) && !g.l.pasts) return;  // no pet yet
  uint8_t b[SAVE_SIZE];
  pack(g, rtc_read(), b);
  set_blob("pet", b, sizeof b);
}
static void load() {
  uint8_t b[SAVE_SIZE];
  size_t len = sizeof b;
  int64_t when = 0;
  const int64_t t = rtc_read();
  if (get_blob("pet", b, len) && unpack(b, len, g, when)) {
    ESP_LOGI(TAG, "pet %d back after %lld s, save of %u bytes", g.species, t && when ? t - when : 0, unsigned(len));
    if (t && when) {
      g.moods = S.moods, g.names = S.names;
      elapse(g, float(t - when), in.hour);
      welcome(g, float(t - when), in.hour);
    }
  }
}

// ---- time and battery

static void read_clock() {
  const int64_t t = rtc_read();
  in.dated = t != 0;
  if (!t) return;
  in.now = from_seconds(seconds(local_time(t)) + S.shift);
  in.hour = in.now.h;
}
struct Log { int64_t t0, t1; int32_t mv0, mv1; };  // since the last charge
static void read_battery(bool keep) {
  const int mv = battery_mv();
  in.battery = mv ? battery_percent(mv) : 100;
  if (!keep || !mv) return;
  Log l;
  size_t len = sizeof l;
  const int64_t t = rtc_read();
  if (!get_blob("bat", &l, len) || len != sizeof l || mv > l.mv1 + 40 || t < l.t1) l = {t, t, mv, mv};
  l.t1 = t;
  l.mv1 = mv;
  set_blob("bat", &l, sizeof l);
  ESP_LOGI(TAG, "battery %d mV, %d%%; %ld mV %lld min ago", mv, in.battery, long(l.mv0), (l.t1 - l.t0) / 60);
}

// ---- sound

// The timer plays, the loop starts and stops: the lock keeps a late note from sounding after the stop.
static SemaphoreHandle_t mouth;
static esp_timer_handle_t singing;
static Sound said;
static uint32_t phrase;
static uint32_t own_voice;
static char spoken[40];
static int spoken_stage;
static int spoken_mood;
static int64_t said_at;
static int note;
static const Song *volatile strummed;  // the guitar: nothing else sounds meanwhile
static bool asked;  // a tune somebody asked for through the Hub is heard, however long the answer took

static void sing(void *) {
  xSemaphoreTake(mouth, portMAX_DELAY);
  if (const Song *s = strummed) {
    const float t = (esp_timer_get_time() - said_at) / 1e6f;
    const int hz = song_hz(*s, t);
    if (hz != note) hz ? tone_on(hz) : tone_off();
    note = hz;
    if (t >= song_length(*s)) {
      strummed = nullptr;
      esp_timer_stop(singing);
    }
  } else if (spoken[0]) {
    const float t = (esp_timer_get_time() - said_at) / 1e6f;
    const int hz = animalese(spoken, g.species, spoken_stage, own_voice, t, spoken_mood);
    if (hz != note) hz ? tone_on(hz) : tone_off();
    note = hz;
    if (t >= animalese_length(spoken)) {
      spoken[0] = 0;
      esp_timer_stop(singing);
    }
  } else if (said != Sound::None) {
    const float t = (esp_timer_get_time() - said_at) / 1e6f;
    const int hz = voice(said, g.species, phrase, t, own_voice);
    if (hz != note) hz ? tone_on(hz) : tone_off();
    note = hz;
    if (t >= voice_length(said)) {
      said = Sound::None;
      esp_timer_stop(singing);
    }
  }
  xSemaphoreGive(mouth);
}
static void hush() {
  esp_timer_stop(singing);  // an error only says it was not running
  xSemaphoreTake(mouth, portMAX_DELAY);
  said = Sound::None;
  spoken[0] = 0;
  strummed = nullptr;
  note = 0;
  tone_off();
  xSemaphoreGive(mouth);
}
static void speak(const char *line, int st, int mood) {
  if (!line || !*line || !S.sound) return;
  if (animalese_length(line) <= 0.f) return;
  hush();
  xSemaphoreTake(mouth, portMAX_DELAY);
  std::strncpy(spoken, line, sizeof(spoken) - 1);
  spoken[sizeof(spoken) - 1] = 0;
  spoken_stage = st;
  spoken_mood = mood;
  own_voice = gene(g, Gene::Voice);
  said_at = esp_timer_get_time();
  xSemaphoreGive(mouth);
  ESP_ERROR_CHECK_WITHOUT_ABORT(esp_timer_start_periodic(singing, 10000));
}
static void play(Sound s) {
  hush();
  if (s == Sound::None || !S.sound) return;
  xSemaphoreTake(mouth, portMAX_DELAY);
  phrase = esp_random();
  own_voice = gene(g, Gene::Voice);
  said_at = esp_timer_get_time();
  said = s;
  xSemaphoreGive(mouth);
  ESP_ERROR_CHECK_WITHOUT_ABORT(esp_timer_start_periodic(singing, 10000));
}
static void strum(const Song *s) {
  hush();
  if (!s || !S.sound) return;
  xSemaphoreTake(mouth, portMAX_DELAY);
  said_at = esp_timer_get_time();
  strummed = s;
  xSemaphoreGive(mouth);
  ESP_ERROR_CHECK_WITHOUT_ABORT(esp_timer_start_periodic(singing, 10000));
}
static void voice_init() {
  mouth = xSemaphoreCreateMutex();
  esp_timer_create_args_t t = {};
  t.callback = sing;
  t.name = "voice";
  configASSERT(mouth);
  ESP_ERROR_CHECK(esp_timer_create(&t, &singing));
}

// ---- the tune you gave him

static char own_text[TUNE_TEXT];
static Song own;
static void use_tune() {
  if (g.song == &own && g.hobby_t > 0 && g.hobby == Hobby::Guitar) { hush(); g.hobby_t = 0; }  // not while he plays it
  in.own = read_song(own_text, own) ? &own : nullptr;
}
static void load_tune() {
  size_t len = sizeof own_text;
  if (!get_blob("tune", own_text, len) || len != sizeof own_text) own_text[0] = 0;
  own_text[TUNE_TEXT - 1] = 0;
  use_tune();
}
static void read_tune() {
  if (!net_tune(own_text)) return;
  use_tune();
  set_blob("tune", own_text, sizeof own_text);
  ESP_LOGI(TAG, "a tune of %d notes", own.count);
}

// ---- network

// ---- the Hub: what he tells it, once a second, and what it asks for
static Diary diary;
static Tells tells;
static long cfg_at = -1;  // seconds since the start: when the settings were changed here, on his own page

static void hub_tick() {
  static HubMsg m;
  static int64_t at = -SEC;
  while (net_hub(m)) {
    if (m.kind == HubMsg::Got) {
      diary_got(diary, m.n);
      set_blob("diary", &diary, sizeof diary);
    } else if (m.kind == HubMsg::Set) {
      if (apply_set(m, S)) {
        set_blob("cfg", &S, sizeof S);
        net_settings(S);
      }
      cfg_at = -1;  // the page's word is the last one now
      net_hub_say("{\"type\":\"was_set\"}");
    } else if (m.kind == HubMsg::Tune) {
      strlcpy(own_text, reinterpret_cast<const char *>(m.data), sizeof own_text);
      use_tune();
      set_blob("tune", own_text, sizeof own_text);
      net_hub_say("{\"type\":\"tuned\"}");
    } else if (m.kind == HubMsg::WantSave) {
      static uint8_t b[SAVE_SIZE];
      static char out[2 * SAVE_SIZE + 40];
      pack(g, rtc_read(), b);
      if (save_json(b, sizeof b, out, sizeof out)) net_hub_say(out);
    } else if (m.kind == HubMsg::Come) {
      call_home(g);  // asked from a phone
    } else if (m.kind == HubMsg::Act) {
      apply_act(g, m);  // Sprint 14: Director fixed-list reaction (dropped if busy/asleep)
    } else if (m.kind == HubMsg::Made) {
      if (apply_made(g, m)) { set_blob("made", &g.made, sizeof g.made); g.made_dirty = false; }
    } else if (m.kind == HubMsg::Place) {
      if (apply_place(g, m)) set_blob("cplace", &g.custom_place, sizeof g.custom_place);
    } else if (m.kind == HubMsg::Card) {
      apply_card(g, m);
    } else if (m.kind == HubMsg::Control) {
      if (apply_ctrl(g, m, in.own) && g.strum) asked = true;
    } else if (m.kind == HubMsg::Visit) {
      apply_visit(g, m);
    } else if (m.kind == HubMsg::Load) {
      static Game was;
      was = g;
      int64_t when = 0;
      const bool ok = unpack(m.data, m.len, g, when);
      if (ok) {
        save();
        tells = Tells{};
      } else g = was;
      net_hub_say(ok ? "{\"type\":\"loaded\",\"ok\":true}" : "{\"type\":\"loaded\",\"ok\":false}");
    }
  }
  if (g.talk_dirty) {
    g.talk_dirty = false;
    net_hub_say(g.talking ? "{\"type\":\"talk\",\"state\":\"start\"}" : "{\"type\":\"talk\",\"state\":\"stop\"}");
  }
  if (now - at < SEC) return;
  at = now;
  const uint32_t t = uint32_t(rtc_read());
  if (diary_watch(diary, tells, g, t)) set_blob("diary", &diary, sizeof diary);
  static char out[800];
  if (pet_json(g, {in.battery, esp_app_get_description()->version, &S, -1}, out, sizeof out)) net_hub_pet(out, cfg_at);
  static char tree[600];
  if (tree_json(g, tree, sizeof tree)) net_hub_tree(tree);
  const int n = news_json(diary, t, out, 240);
  net_hub_news(n ? diary.e[0].n : 0, out);
}

static void read_news(int64_t &dark_since) {
  News n;
  if (!net_news(n)) return;
  if (n.settings && valid(n.s) && memcmp(&n.s, &S, sizeof S)) {
    if (n.s.bright != S.bright || n.s.sound != S.sound || n.s.sleep != S.sleep || n.s.claude != S.claude ||
        n.s.weather != S.weather || n.s.clock != S.clock || n.s.moods != S.moods || n.s.names != S.names) cfg_at = long(now / SEC);
    if (strcmp(n.s.place, S.place)) air_home.at = 0;  // that was the old place's
    S = n.s;
    set_blob("cfg", &S, sizeof S);
  }
  if (n.settings && memcmp(&n.brain, &B, sizeof B)) {
    B = n.brain;
    set_blob("desk", &B, sizeof B);
  }
  if (n.time) {
    const int64_t was = rtc_read(), is = int64_t(time(nullptr)) + 3600;
    rtc_set(is);
    if (was) dark_since += is - was;  // a corrected clock is not time gone by
    ESP_LOGI(TAG, "clock corrected by %lld s", was ? is - was : 0);
    g.touched = true;
  }
  if (n.sky) {
    in.sky = n.here.sky;
    sky_at = now;
    air_home = {n.here, rtc_read()};
  }
  if (n.city >= 0) air_town = {n.there, rtc_read()}, town_is = n.city;
  if (n.sky || (n.time && !S.place[0])) fresh_at = now;
  read_clock();
}
static void keep_fresh() {
  in.south = S.place[0] && S.lat < 0;
  in.rise = S.rise;
  in.set = S.set;
  if (!S.place[0] || now - sky_at > 3 * 3600 * SEC) in.sky = Sky::Clear;
  if (g.screen == Screen::Island && S.ssid[0] && now - fresh_at > 1800 * SEC && now - try_at > 600 * SEC && !net_busy()) {
    try_at = now;
    net_fetch();
  }
  const int city = city_of(g);
  static int asked = -1;
  static int64_t asked_at = 0;
  if (city >= 0 && g.screen == Screen::Island && S.ssid[0] && (S.weather || S.clock) && (city != asked || now - asked_at > 600 * SEC) && !net_busy()) {
    asked = city;
    asked_at = now;
    net_fetch(city);
  }
  in.linked = net_linked();
  static int64_t looked = 0;
  if (now - looked >= SEC || !looked) {
    looked = now;
    in.out = outside(g, S, in, air_home, air_town, town_is, rtc_read());
  }
}
static void read_mail() {
  bool changed = g.mail_read;
  if (g.mail_read) pop_mail(box);
  g.mail_read = false;
  static Mail m;
  const Frame f = net_mail(m);
  if (f == Frame::Text) put_mail(box, m.text, g.screen == Screen::Mail);
  if (f == Frame::Visit) g.invited = true;
  if (changed || f == Frame::Text) set_blob("mail", &box, sizeof box);
  if (f != Frame::Other) { news = true; ESP_LOGI(TAG, "%s, %d unread", f == Frame::Visit ? "a visit" : "mail", box.n); }
  in.mail = box.n ? box.text[0] : nullptr;
  in.unread = box.n;
}
static void feel_usb() {  // once a second
  static Supply supply;
  static int64_t at = -SEC;
  if (now - at < SEC) return;
  at = now;
  on_usb = plugged(supply, usb_line(), battery_mv());
}
static void keep_line(int64_t woke, bool dark) {
  static int64_t spoke = -60 * SEC;  // long enough for the answer to come back
  const int64_t t = esp_timer_get_time();
  if (g.talking) spoke = t;
  const bool there = g.screen == Screen::Island || g.screen == Screen::Mail;
  net_stay(B.token[0] && S.ssid[0] && there && (on_usb || t - spoke < 25 * SEC || (!dark && now - woke < 20 * SEC)));
}
static void keep_claude(bool dark, float dt) {  // Bluetooth only on USB
  static Watch watch;
  static int64_t retry = 0, tick = 0;
  const bool there = g.screen == Screen::Island || g.screen == Screen::Mail || g.screen == Screen::Ask || g.screen == Screen::Buddy, wanted = S.claude && on_usb && there && !setup_up();
  if (claude_on() && !wanted) claude_stop();
  if (!claude_on() && wanted && now >= retry && !claude_start(in.battery, on_usb)) {
    retry = now + 60 * SEC;
    ESP_LOGE(TAG, "no Bluetooth, again in a minute");
  }
  static Heard &h = *new Heard();  // in.ask points into it; on the heap: fixed memory is full
  if (claude_on()) {
    if (now - tick > SEC) { tick = now; claude_tick(in.battery, on_usb, battery_mv(), stage(g) + 1); }
    h = claude_heard();
  } else
    h = Heard();
  in.ask = h.age >= 0 && h.age < 30 && *h.last.ask.id ? &h.last.ask : nullptr;
  if (!in.dated && h.time) {  // no clock yet: take the computer's
    rtc_set(from_local(from_seconds(h.time + h.tz - S.shift)));
    read_clock();
  }
  in.claude = follow(watch, h.last, h.age, now / 1e6);
  in.pair = h.code;
  in.said = &h.last;
  if (g.screen == Screen::Buddy) in.face = claude_face(buddy_mood(g, in), dt);
  if (dark && in.claude != Claude::Waiting) g.claude = in.claude;  // over before he could tell you
  if (in.claude != Claude::Waiting) shown = false;
  else if (!dark) shown = true;
}
static void tell() {
  static bool missed;
  if (now - hand < 24 * 3600 * SEC) missed = false;
  else if (!missed && on_usb && g.screen == Screen::Island && g.trip == 0 && !g.nap && !pet_night(in.hour)) {
    missed = true;
    g.moments |= 1 << int(Moment::Misses);
  }
  for (int i = 0; i < int(Moment::Count); i++)
    if (g.moments >> i & 1) net_moment(Moment(i));
  g.moments = 0;
}
static void setup_input() {
  static uint8_t code[QR * QR];
  static char shown[64];
  char text[64] = "";
  if (setup_joined()) snprintf(text, sizeof text, SETUP_URL "/");
  else if (setup_up()) snprintf(text, sizeof text, "WIFI:T:WPA;S:" SETUP_SSID ";P:%08d;;", in.code);
  if (strcmp(text, shown)) {
    strcpy(shown, text);
    if (text[0] && !qr(text, code)) ESP_LOGE(TAG, "no QR");
  }
  in.qr = text[0] ? code : nullptr;
  const Step s = setup_step();
  in.link = s == Step::None ? Link::None : s == Step::Busy ? Link::Busy : s == Step::Ok ? Link::Ok : Link::Bad;
}

extern "C" void app_main() {
  board_init();
  voice_init();
  esp_err_t e = nvs_flash_init();
  if (e != ESP_OK) ESP_LOGE(TAG, "storage: %s. Nothing is kept", esp_err_to_name(e));  // never erase: the pet lives there
  auto *fb = (uint16_t *)heap_caps_malloc(W * H * 2, MALLOC_CAP_DMA);
  configASSERT(fb);

  Settings kept;
  size_t len = sizeof kept;
  if (get_blob("cfg", &kept, len)) load_settings(&kept, len, S);
  Brain paired;
  len = sizeof paired;
  if (get_blob("desk", &paired, len) && len == sizeof paired && valid(paired)) B = paired;
  static Box stored;
  len = sizeof stored;
  if (get_blob("mail", &stored, len) && len == sizeof stored && valid(stored)) box = stored;
  static Diary kept_diary;
  len = sizeof kept_diary;
  if (get_blob("diary", &kept_diary, len) && len == sizeof kept_diary && valid(kept_diary)) diary = kept_diary;
  roll_init();
  read_clock();
  ESP_LOGI(TAG, "clock %04d-%02d-%02d %02d:%02d", in.now.y, in.now.mo, in.now.d, in.now.h, in.now.mi);
  g.rng = esp_random() | 1;
  stir_rng(g, g.id ^ uint32_t(g.life));
  load();
  len = sizeof g.made;
  if (!get_blob("made", &g.made, len) || len != sizeof g.made) g.made = {};
  len = sizeof g.custom_place;
  if (!get_blob("cplace", &g.custom_place, len) || len != sizeof g.custom_place) g.custom_place = {};
  read_battery(true);
  load_tune();
  net_start(S, B, own_text);

  Rest rest;
  bool dark = false, unlit = true, swallow = true, was_c = false;
  int64_t c_at = 0;  // when the bottom button went down
  int64_t dark_since = 0;
  bool glance = false;  // it woke by itself: dark again sooner
  int64_t last = esp_timer_get_time(), active = last, woke = last, saved = last, minute = last, hour = last, felt = last;
  int64_t looked = last;
  bool call = false;  // he has something to show: light up by himself
  int slowest = 0;
  now = hand = last;
  int64_t touch = last - 60000000;  // nobody yet: it starts quiet
  Lean leaning;
  Steps walk;
  Pocket carried;
  TickType_t tick = xTaskGetTickCount();

  for (;;) {
    g.moods = S.moods, g.names = S.names;
    if (dark) {
      if (net_awake() || claude_on()) vTaskDelay(pdMS_TO_TICKS(50));
      else light_sleep(500);
      now = esp_timer_get_time();
      read_news(dark_since);
      feel_usb();
      read_mail();
      keep_line(woke, true);
      keep_claude(true, 0);
      if (now - looked > SEC) {
        looked = now;
        read_clock();
        tell();
        hub_tick();
        const int64_t t = rtc_read(), gone = t && dark_since ? t - dark_since : 0;
        call = on_usb && g.screen == Screen::Island && (news || (in.claude == Claude::Waiting && !shown) || (g.trip > 0 && gone >= g.trip)) && !pet_night(in.hour) && (!g.nap || gone > 3600);
      }
      if (now - hour > 3600 * SEC) {
        read_battery(true);
        hour = now;
      }
      const bool button = pressed(PIN_A) || pressed(PIN_B) || pressed(PIN_C);
      bool up = false;
      float a[3];
      if (now - felt >= 450000 && motion(a)) {
        up = picked_up(rest, a[0], a[1], a[2]);
        felt = now;
      }
      if (button || up) hand = now;
      if (button) touch = now;
      if (!button && !up && !call && in.pair < 0) continue;
      call = false;
      const int64_t t = rtc_read();
      read_clock();
      if (g.screen == Screen::Island && t && dark_since) {
        elapse(g, float(t - dark_since), in.hour);
        welcome(g, float(t - dark_since), in.hour);
      }
      read_battery(false);
      screen_power(true);
      dark = false;
      unlit = swallow = true;
      now = last = active = woke = saved = minute = esp_timer_get_time();
      glance = !button;
      tick = xTaskGetTickCount();
    }

    const Power pwr = power_policy(in.battery, on_usb, (now - active) / 1e6f, S.sleep);
    vTaskDelayUntil(&tick, pdMS_TO_TICKS(1000 / pwr.fps));
    now = esp_timer_get_time();
    const float dt = std::min((now - last) / 1e6f, .25f);
    last = now;
    in.a = pressed(PIN_A);
    in.b = pressed(PIN_B);
    const bool c = pressed(PIN_C);
    float a[3];
    in.shake = false;
    in.pocket = false;
    in.clap = false;
    in.blow = false;
    in.beat_bpm = 0;
    in.flick_cast = false;
    in.flick_yank = false;
    in.tilt = 0;
    in.steps = 0;
    static Mic mic;
    static Beat beat;
    static FaceDown fdown;
    static Flick flick;
    static BeamGuard bguard;
    static NfcLog nfc_log;
    static float prev_hpa = 0.f;
    static AdpcmState ptt_enc;
    static uint8_t *ptt_buf = nullptr;
    static size_t ptt_len = 0;
    // All the microphone has since the last picture. Talking keeps every sample; else the newest is enough.
    static int16_t pcm[128], chunk[128];
    int got_pcm = 0;
    for (int k = 0; k < 40; k++) {
      const int n = mic_read(chunk, 128);
      if (n <= 0) break;
      if (n == 128 || !got_pcm) {
        std::memcpy(pcm, chunk, size_t(n) * sizeof *pcm);
        got_pcm = n;
      }
      if (g.talking) {
        if (!ptt_len) {
          ptt_enc = AdpcmState{};
          ptt_buf = net_voice_buf();
        }
        if (ptt_buf) ptt_len += adpcm_encode(ptt_enc, chunk, n, ptt_buf + ptt_len, VOICE_MOST - ptt_len);
      }
      if (n < 128) break;
    }
    if (!g.talking && ptt_len) {
      if (B.token[0] && S.ssid[0]) net_voice_send(ptt_len);
      else emote(g, Emote::Question, "no hub");
      ptt_len = 0;
    }
    if (net_voice_lost()) emote(g, Emote::Question, "no hub");
    if (got_pcm > 0) {
      if (!g.talking) {
        const MicEvent me = mic_detect(mic, pcm, got_pcm, dt);
        in.clap = me == MicEvent::Clap;
        in.blow = me == MicEvent::Blow;
        in.beat_bpm = beat_detect(beat, pcm, got_pcm, dt);
      }
    }
    BeamPacket bp{};
    if (radio_beam_poll(bp)) beam_apply(g, bguard, bp);
    uint8_t nfc_uid[10];
    if (const int ulen = grove_nfc_poll(nfc_uid); ulen > 0) apply_nfc_tap(g, nfc_log, nfc_uid, ulen, today(g, in));
    bool moved = false;
    if (motion(a)) {
      in.face_down = face_down(fdown, a[0], a[1], a[2], dt);
      in.shake = !in.face_down && now - woke > 1500000 && std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]) > 2.0f;
      const FlickEvent fe = in.face_down ? FlickEvent::None : flick_detect(flick, a[0], a[1], a[2], dt);
      in.flick_cast = fe == FlickEvent::Cast;
      in.flick_yank = fe == FlickEvent::Yank;
      // Landscape: the board's Y axis runs left-right, + when the left side is up.
      in.tilt = lean(leaning, a[1], dt, moved);
      in.steps = steps(walk, a[0], a[1], a[2], dt);
      in.pocket = pocketed(carried, a[0], a[1], a[2], dt);
    }
    if (in.a || in.b || c || in.shake || moved) {
      touch = now;
      active = hand = now;
      glance = false;
    }
    if (g.screen == Screen::Setup || g.casts > 0 || strummed) active = now;  // stays lit while he fishes or you hear him play
    if (now - minute > 60 * SEC) {
      read_battery(false);
      EnvReading env{};
      if (grove_env_read(env.temp_c, env.hum_pct, env.hpa)) {
        env.valid = true;
        apply_env(g, env, prev_hpa);
        prev_hpa = env.hpa;
      }
      ESP_LOGI(TAG, "slowest picture %d us", slowest);
      slowest = 0;
      minute = now;
    }
    if (now - hour > 3600 * SEC) {
      read_battery(true);
      hour = now;
    }
    read_news(dark_since);
    read_tune();
    read_clock();
    keep_fresh();
    feel_usb();
    read_mail();
    keep_line(woke, false);
    keep_claude(false, dt);
    if (in.pair >= 0) active = now;  // time to read the code
    if (g.scene != Scene::None) active = now;    // a flight, a lesson: they all end
    news = false;

    const Power pwr_now = power_policy(in.battery, on_usb, (now - active) / 1e6f, glance ? std::min<int>(20, S.sleep) : S.sleep);
    in.dock = pwr_now.dock;
    bool off = !on_usb && (now - active > int64_t(pwr_now.sleep_sec) * SEC);
    if (in.face_down) { hush(); off = true; }  // Sprint 28.1: instant mute + screen off when face-down
    if (in.pocket && !(in.a || in.b || c)) off = true;  // in a pocket: dark until it lies still and is picked up
    in.c = false;
    if (swallow) {  // the press that woke it does nothing else
      swallow = in.a || in.b || c;
      in.a = in.b = false;
    } else {
      if (c && !was_c) { save(); c_at = now; }  // held on, it cuts the power
      if (was_c && !c) {  // a press, or held a second: the screen off
        if (now - c_at < 900000) in.c = true;
        else off = true;
      }
    }
    was_c = c && !swallow;

    if (g.screen == Screen::Setup) setup_input();
    const Screen before = g.screen;
    roll_step();
    in.photos = roll_count();
    update(g, in, dt);
    if (g.decision) {
      if (!claude_decide_send(g.answered, g.decision > 0)) g.answered[0] = 0;  // not sent: it may be asked again
      g.decision = 0;
    }
    tell();
    hub_tick();
    if (before == Screen::Setup && in.link == Link::Busy) off = false;  // it is joining your network
    if (off && (g.screen == Screen::Clock || g.screen == Screen::Setup || g.screen == Screen::Mail || g.screen == Screen::Album || g.screen == Screen::Ask || g.screen == Screen::Buddy)) g.screen = Screen::Island;
    if (g.screen == Screen::Setup && before != Screen::Setup) {
      in.code = 10000000 + esp_random() % 90000000;
      in.qr = nullptr;
      in.link = Link::None;
      setup_open(in.code);
    }
    if (before == Screen::Setup && g.screen != Screen::Setup) setup_close();
    if (g.clock_set) {
      rtc_set(from_local(from_seconds(seconds(g.clock) - S.shift)));
      g.clock_set = false;
      read_clock();
      save();
    }
    if (g.shot != Snap::None && !off) take(fb);
    turn_page();
    if (strummed && !(g.hobby_t > 0 && g.hobby == Hobby::Guitar)) hush();
    if (g.strum) {
      if (asked || audible((now - touch) / 1e6f)) strum(g.song);
      g.strum = asked = false;
    }
    if (g.speak_line) {
      const bool speech_sfx = g.sound == Sound::None || g.sound == Sound::Chat || g.sound == Sound::Hello ||
                              g.sound == Sound::Happy || g.sound == Sound::No;
      if (speech_sfx && audible((now - touch) / 1e6f) && !strummed) {
        const int mood = (g.emote == Emote::Love || g.emote == Emote::Laugh || g.emote == Emote::Star ||
                          g.emote == Emote::Music || g.emote == Emote::Wow) ? 1
                       : (g.emote == Emote::Angry || g.emote == Emote::Tear || g.emote == Emote::Sweat ||
                          g.emote == Emote::Stuffed) ? -1 : 0;
        speak(g.says, int(stage(g)), mood);
        g.sound = Sound::None;
      }
      g.speak_line = false;
    }
    if (g.screen == Screen::Mail && before != Screen::Mail && in.mail && audible((now - touch) / 1e6f) && !strummed) {
      speak(in.mail, int(stage(g)), 1);
    }
    if (g.ir_fire) {
      ir_send_nec(nec_frame(0x00, 0x0D));  // Sprint 32.1: GPIO19 IR Magic Wand
      g.ir_fire = false;
    }
    if (g.sound != Sound::None) {
      if (audible((now - touch) / 1e6f) && !strummed) play(g.sound);
      g.sound = Sound::None;
    }
    if ((g.touched && now - saved > 2 * SEC) || now - saved > 60 * SEC) {
      save();
      g.touched = false;
      saved = now;
    }
    if (off) {
      save();
      while (roll_step()) {}
      g.touched = false;
      hush();
      screen_power(false);
      dark = true;
      dark_since = rtc_read();
      rest = Rest();
      carried = Pocket();
      was_c = false;
      continue;
    }
    const int64_t t0 = esp_timer_get_time();
    render(g, in, fb);
    slowest = std::max(slowest, int(esp_timer_get_time() - t0));
    screen_show(fb);
    static int light;
    const int want_light = pwr_now.dim ? 1 : S.bright;
    if (unlit || light != want_light) screen_light(light = want_light);  // after the first picture
    unlit = false;
  }
}
