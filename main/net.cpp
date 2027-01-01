#include "net.h"
#include "../core/outside.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <ctime>
#include <sys/time.h>
#include "esp_crt_bundle.h"
#include "esp_event.h"
#include "esp_heap_caps.h"
#include "voice_stream.h"
#include "esp_http_client.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "lwip/sockets.h"
#include "desk.h"
#include "roll.h"

extern const char page_html[] asm("_binary_page_html_start");
extern const char tokens_css[] asm("_binary_tokens_css_start");
extern const char base_css[] asm("_binary_base_css_start");

static const char *TAG = "net";
static const uint8_t AP_IP[4] = {172, 29, 71, 1};
enum { UP = 1, FAILED = 2, STOP = 4 };  // event bits; STOP: leave what you are doing
enum class Do : uint8_t { Link, Fetch, Open, Close, Save };
struct Order { Do what; int code; };

static EventGroupHandle_t bits;
static QueueHandle_t orders;
static SemaphoreHandle_t lock;
struct Hold { Hold() { xSemaphoreTake(lock, portMAX_DELAY); } ~Hold() { xSemaphoreGive(lock); } };
// Behind the lock
static Settings cur;
static Brain brain;
static Form form;
static News news;
static bool fresh;
static char tune[TUNE_TEXT];  // for his guitar
static bool tune_new;
static char scan_json[2048] = "[]";

static std::atomic<int> pending{0}, guests{0}, reason{0};
static std::atomic<bool> ap_up{false}, joining{false}, dns_run{false};
static std::atomic<Step> step{Step::None};
static std::atomic<Sky> step_sky{Sky::Clear};
static std::atomic<bool> stay{false}, radio{false}, refused{false};
static std::atomic<uint32_t> moments[int(Moment::Count)];  // when, in seconds since the start; 0: nothing to tell
static std::atomic<int64_t> call_at{0};  // the next try
static QueueHandle_t letters;
struct Letter { Frame what; Mail m; };
static httpd_handle_t server;
static esp_netif_t *ap_if;

static void on_event(void *, esp_event_base_t base, int32_t id, void *data) {
  if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) xEventGroupSetBits(bits, UP);
  if (base != WIFI_EVENT) return;
  if (id == WIFI_EVENT_AP_STACONNECTED) guests++;
  if (id == WIFI_EVENT_AP_STADISCONNECTED && guests > 0) guests--;
  if (id == WIFI_EVENT_STA_DISCONNECTED) {
    reason = ((wifi_event_sta_disconnected_t *)data)->reason;
    xEventGroupClearBits(bits, UP);
    xEventGroupSetBits(bits, FAILED);
  }
}

// ---- the stick's own network

// Only for guests of the stick's own network, not for the home network it joins meanwhile.
static bool guest(httpd_req_t *r) {
  const int fd = httpd_req_to_sockfd(r);
  auto ours = [&](auto ask, int n) {
    sockaddr_storage a = {};
    socklen_t len = sizeof a;
    if (ask(fd, (sockaddr *)&a, &len)) return false;
    const uint8_t *ip = a.ss_family == AF_INET6 ? (uint8_t *)&((sockaddr_in6 *)&a)->sin6_addr + 12 : (uint8_t *)&((sockaddr_in *)&a)->sin_addr;
    return !memcmp(ip, AP_IP, n);
  };
  return ours(lwip_getsockname, 4) && ours(lwip_getpeername, 3);
}
static esp_err_t refuse(httpd_req_t *r, const char *status) {
  httpd_resp_set_status(r, status);
  return httpd_resp_sendstr(r, "{}");
}
static esp_err_t json(httpd_req_t *r, const char *text) {
  httpd_resp_set_type(r, "application/json");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_sendstr(r, text);
}
static esp_err_t on_file(httpd_req_t *r) {
  if (!guest(r)) return refuse(r, "403 Forbidden");
  const char *file = (const char *)r->user_ctx;
  httpd_resp_set_type(r, file == page_html ? "text/html" : "text/css");
  return httpd_resp_sendstr(r, file);
}
static esp_err_t on_settings(httpd_req_t *r) {
  if (!guest(r)) return refuse(r, "403 Forbidden");
  Settings s;
  Brain b;
  static char song[TUNE_TEXT], quoted[2 * TUNE_TEXT + 3], out[920 + sizeof quoted];  // one server task
  { Hold h; s = cur; b = brain; memcpy(song, tune, sizeof song); }
  char ssid[6 * 33], place[6 * 64];
  if (!json_text(s.ssid, ssid, sizeof ssid) || !json_text(s.place, place, sizeof place) || !json_text(song, quoted, sizeof quoted)) return ESP_FAIL;
  char host[sizeof b.host + 16];
  brain_url(b, host, sizeof host);
  snprintf(out, sizeof out, "{\"ssid\":%s,\"has_pass\":%s,\"place\":%s,\"sound\":%d,\"claude\":%d,\"bright\":%d,\"sleep\":%d,\"weather\":%d,\"clock\":%d,\"moods\":%d,\"names\":%d,\"brain\":\"%s\",\"paired\":%s,\"tune\":%s}", ssid,
           s.pass[0] ? "true" : "false", place, s.sound, s.claude, s.bright, s.sleep, s.weather, s.clock, s.moods, s.names, host, b.token[0] && !refused ? "true" : "false", quoted);
  return json(r, out);
}
static esp_err_t on_photos(httpd_req_t *r) {
  if (!guest(r)) return refuse(r, "403 Forbidden");
  static Shot all[SHOTS];  // one server task
  constexpr size_t SIZE = SHOTS * 64 + 8;
  static char *const out = (char *)malloc(SIZE);  // PSRAM
  if (!out) return refuse(r, "500 Internal Server Error");
  const int n = roll_list(all);
  size_t at = snprintf(out, SIZE, "[");
  for (int k = 0; k < n; k++) {
    const int i = shot_nth(all, n, k);
    if (i < 0) break;
    const Shot &s = all[i];
    at += snprintf(out + at, SIZE - at, "%s{\"n\":%d,\"him\":%d,\"t\":\"", k ? "," : "", i, s.who == uint8_t(Snap::Him));
    if (s.year) at += snprintf(out + at, SIZE - at, "%04u-%02u-%02u %02u:%02u", s.year % 10000u, s.month % 100u, s.day % 100u, s.hour % 100u, s.minute % 100u);
    at += snprintf(out + at, SIZE - at, "\"}");
  }
  snprintf(out + at, SIZE - at, "]");
  return json(r, out);
}
static esp_err_t on_photo(httpd_req_t *r) {  // /photo?n=slot: the pixels, RGB565, low byte first
  if (!guest(r)) return refuse(r, "403 Forbidden");
  char q[16], v[4];
  if (httpd_req_get_url_query_str(r, q, sizeof q) != ESP_OK || httpd_query_key_value(q, "n", v, sizeof v) != ESP_OK) return refuse(r, "400 Bad Request");
  const int n = atoi(v);
  static char part[2048];  // one server task
  if (!roll_read(n, 0, part, 2)) return refuse(r, "404 Not Found");
  httpd_resp_set_type(r, "application/octet-stream");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  for (int at = 0; at < SHOT_BYTES; at += sizeof part) {
    const int len = std::min<int>(sizeof part, SHOT_BYTES - at);
    if (!roll_read(n, at, part, len) || httpd_resp_send_chunk(r, part, len) != ESP_OK) return ESP_FAIL;
  }
  return httpd_resp_send_chunk(r, nullptr, 0);
}
static esp_err_t on_scan(httpd_req_t *r) {
  if (!guest(r)) return refuse(r, "403 Forbidden");
  static char out[sizeof scan_json];  // one server task
  { Hold h; memcpy(out, scan_json, sizeof out); }
  return json(r, out);
}
static esp_err_t on_status(httpd_req_t *r) {
  if (!guest(r)) return refuse(r, "403 Forbidden");
  static const char *const names[] = {"busy", "busy", "ok", "wifi", "pass", "place", "sky", "brain", "code"};
  const Step s = step;
  char found[sizeof cur.found], out[160];
  { Hold h; memcpy(found, cur.found, sizeof found); if (!cur.ssid[0] || !cur.located) found[0] = 0; }
  snprintf(out, sizeof out, "{\"step\":\"%s\",\"found\":\"%s\",\"sky\":%d}", names[int(s)], found, int(step_sky.load()));
  return json(r, out);
}
static void order(Do what, int code = 0) {
  pending++;
  const Order o = {what, code};
  if (!xQueueSend(orders, &o, 0)) pending--;
}
static esp_err_t on_save(httpd_req_t *r) {
  if (!guest(r)) return refuse(r, "403 Forbidden");
  if (step == Step::Busy) return refuse(r, "409 Conflict");
  constexpr size_t SIZE = 1024 + 3 * TUNE_TEXT;
  static char *const body = (char *)malloc(SIZE);  // PSRAM
  static char song[TUNE_TEXT];  // one server task
  if (!body) return refuse(r, "500 Internal Server Error");
  if (r->content_len == 0 || r->content_len > SIZE) return refuse(r, "413 Content Too Large");
  for (size_t got = 0; got < r->content_len;) {
    const int n = httpd_req_recv(r, body + got, r->content_len - got);
    if (n <= 0) return ESP_FAIL;
    got += n;
  }
  Form f;
  { Hold h; f.s = cur; f.brain = brain; }
  if (!parse_form(body, r->content_len, f)) return refuse(r, "400 Bad Request");
  const int sung = form_tune(body, r->content_len, song);
  if (sung < 0) return refuse(r, "422 Unprocessable Content");
  { Hold h; form = f; if (sung) { tune_new |= strcmp(tune, song) != 0; memcpy(tune, song, sizeof tune); } }
  step = Step::Busy;
  order(Do::Save);
  return json(r, "{}");
}
static esp_err_t on_other(httpd_req_t *r, httpd_err_code_t) {  // whatever a phone asks to see if it is online
  if (!guest(r)) return refuse(r, "403 Forbidden");
  httpd_resp_set_status(r, "302 Found");
  httpd_resp_set_hdr(r, "Location", SETUP_URL "/");
  return httpd_resp_sendstr(r, "Setup");  // iOS wants a body
}

static void dns_task(void *) {
  const int s = socket(AF_INET, SOCK_DGRAM, 0);
  sockaddr_in me = {};
  me.sin_family = AF_INET;
  me.sin_port = htons(53);
  memcpy(&me.sin_addr, AP_IP, 4);
  const timeval wait = {0, 300000};
  setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &wait, sizeof wait);
  if (s < 0 || bind(s, (sockaddr *)&me, sizeof me)) ESP_LOGE(TAG, "no DNS: %d", errno);
  else while (dns_run) {
    uint8_t p[512];
    sockaddr_in from;
    socklen_t len = sizeof from;
    const int n = recvfrom(s, p, sizeof p, 0, (sockaddr *)&from, &len);
    const size_t out = n > 0 ? dns_answer(p, n, sizeof p, AP_IP) : 0;
    if (out) sendto(s, p, out, 0, (sockaddr *)&from, len);
  }
  if (s >= 0) close(s);
  pending--;  // the port is free again
  vTaskDelete(nullptr);
}

static void look_around() {  // the networks near, for the page
  if (esp_wifi_scan_start(nullptr, true) != ESP_OK) return;
  uint16_t n = 20;
  auto *found = (wifi_ap_record_t *)calloc(n, sizeof(wifi_ap_record_t));
  if (found && esp_wifi_scan_get_ap_records(&n, found) == ESP_OK) {
    Hold h;
    size_t at = snprintf(scan_json, sizeof scan_json, "[");
    for (int i = 0; i < n; i++) {
      char name[6 * 33];
      if (!found[i].ssid[0] || !json_text((const char *)found[i].ssid, name, sizeof name)) continue;
      if (at + strlen(name) + 24 > sizeof scan_json) break;
      at += snprintf(scan_json + at, sizeof scan_json - at, "%s{\"ssid\":%s,\"open\":%d}", at > 1 ? "," : "", name,
                     found[i].authmode == WIFI_AUTH_OPEN);
    }
    snprintf(scan_json + at, sizeof scan_json - at, "]");
  }
  free(found);
}

static void radio_off() {
  esp_wifi_stop();
  xEventGroupClearBits(bits, UP);
  radio = false;  // last: the stick may sleep from here on
}
static void open_setup(int code) {
  if (server) return;
  radio_off();
  step = Step::None;
  guests = 0;
  wifi_config_t c = {};
  strcpy((char *)c.ap.ssid, SETUP_SSID);
  c.ap.ssid_len = strlen(SETUP_SSID);
  snprintf((char *)c.ap.password, sizeof c.ap.password, "%08d", code);
  c.ap.authmode = WIFI_AUTH_WPA2_PSK;
  c.ap.max_connection = 2;
  esp_wifi_set_mode(WIFI_MODE_APSTA);
  esp_wifi_set_config(WIFI_IF_AP, &c);
  radio = true;
  if (esp_wifi_start() != ESP_OK) { step = Step::Wifi; return; }

  esp_netif_ip_info_t ip = {};
  memcpy(&ip.ip, AP_IP, 4);
  memcpy(&ip.gw, AP_IP, 4);
  ip.netmask.addr = htonl(0xFFFFFF00);
  static char url[] = SETUP_URL;
  esp_netif_dhcps_stop(ap_if);
  ESP_ERROR_CHECK_WITHOUT_ABORT(esp_netif_set_ip_info(ap_if, &ip));
  esp_netif_dhcps_option(ap_if, ESP_NETIF_OP_SET, ESP_NETIF_CAPTIVEPORTAL_URI, url, strlen(url));
  ESP_ERROR_CHECK_WITHOUT_ABORT(esp_netif_dhcps_start(ap_if));

  httpd_config_t h = HTTPD_DEFAULT_CONFIG();
  h.stack_size = 6144;
  h.lru_purge_enable = true;
  h.max_uri_handlers = 12;
  if (httpd_start(&server, &h) != ESP_OK) { server = nullptr; step = Step::Wifi; return; }
  const httpd_uri_t pages[] = {
      {"/", HTTP_GET, on_file, (void *)page_html}, {"/tokens.css", HTTP_GET, on_file, (void *)tokens_css},
      {"/base.css", HTTP_GET, on_file, (void *)base_css}, {"/settings", HTTP_GET, on_settings, nullptr},
      {"/photos", HTTP_GET, on_photos, nullptr}, {"/photo", HTTP_GET, on_photo, nullptr},
      {"/scan", HTTP_GET, on_scan, nullptr}, {"/status", HTTP_GET, on_status, nullptr}, {"/save", HTTP_POST, on_save, nullptr}};
  for (auto &p : pages) httpd_register_uri_handler(server, &p);
  httpd_register_err_handler(server, HTTPD_404_NOT_FOUND, on_other);
  dns_run = true;
  pending++;
  if (!xTaskCreate(dns_task, "dns", 3072, nullptr, 2, nullptr)) { dns_run = false; pending--; }
  ap_up = true;
  look_around();
}
static void close_setup() {
  ap_up = false;
  dns_run = false;
  if (server) httpd_stop(server);
  server = nullptr;
  guests = 0;
  step = Step::None;
  radio_off();
}

// ---- your network

static bool stopped() { return xEventGroupGetBits(bits) & STOP; }

static Step join(const Settings &s, bool line = false) {  // for the line: only as long as it is wanted
  if (!ap_up && xEventGroupGetBits(bits) & UP) return Step::Ok;  // still there, for the brain
  wifi_config_t c = {};
  memcpy(c.sta.ssid, s.ssid, strnlen(s.ssid, 32));
  memcpy(c.sta.password, s.pass, strnlen(s.pass, 64));
  c.sta.threshold.authmode = s.pass[0] ? WIFI_AUTH_WPA_PSK : WIFI_AUTH_OPEN;  // never an open twin of a closed one
  c.sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
  c.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
  if (!ap_up) {
    esp_wifi_set_mode(WIFI_MODE_STA);
    radio = true;
    if (esp_wifi_start() != ESP_OK) return Step::Wifi;
  } else {
    esp_wifi_disconnect();
    vTaskDelay(pdMS_TO_TICKS(200));  // let its event pass
  }
  if (esp_wifi_set_config(WIFI_IF_STA, &c) != ESP_OK) return Step::Wifi;
  Step why = Step::Wifi;
  const TickType_t start = xTaskGetTickCount();
  for (int attempt = 0; attempt < 3; attempt++) {
    const int left = 20000 - int(pdTICKS_TO_MS(xTaskGetTickCount() - start));
    if (left <= 0) break;
    xEventGroupClearBits(bits, UP | FAILED);
    esp_wifi_connect();
    EventBits_t b = 0;
    for (int ms = 0; ms < left && !(b & (UP | FAILED | STOP)) && (!line || stay); ms += 250)
      b = xEventGroupWaitBits(bits, UP | FAILED | STOP, pdFALSE, pdFALSE, pdMS_TO_TICKS(250));
    if (b & UP) return Step::Ok;
    if (!(b & FAILED)) break;
    const int r = reason;
    ESP_LOGW(TAG, "not joined: reason %d", r);
    if (r == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT || r == WIFI_REASON_HANDSHAKE_TIMEOUT || r == WIFI_REASON_AUTH_FAIL ||
        r == WIFI_REASON_AUTH_EXPIRE || r == WIFI_REASON_MIC_FAILURE) why = Step::Pass;
    else why = Step::Wifi;
  }
  return why;
}

static bool get(const char *url, char *out, size_t cap, bool cut_ok = false) {
  esp_http_client_config_t c = {};
  c.url = url;
  c.crt_bundle_attach = esp_crt_bundle_attach;
  c.timeout_ms = 8000;
  c.disable_auto_redirect = true;
  c.user_agent = "M5PetStick";
  esp_http_client_handle_t h = esp_http_client_init(&c);
  if (!h) return false;
  int n = -1;
  if (esp_http_client_open(h, 0) == ESP_OK && esp_http_client_fetch_headers(h) >= 0 && esp_http_client_get_status_code(h) == 200)
    n = esp_http_client_read_response(h, out, cap - 1);
  esp_http_client_cleanup(h);
  if (n <= 0 || (n >= int(cap) - 1 && !cut_ok)) return false;
  out[n] = 0;
  return true;
}

static bool forecast(float lat, float lon, char *body, size_t cap, Report &r) {
  char url[384];
  snprintf(url, sizeof url,
           "https://api.open-meteo.com/v1/forecast?latitude=%.2f&longitude=%.2f"
           "&current=weather_code,temperature_2m,relative_humidity_2m"
           "&daily=sunrise,sunset&forecast_days=1&timezone=auto", lat, lon);
  return get(url, body, cap) && parse_weather(body, r);
}

// Joins, then time, place, weather. Fills n; whatever worked is kept.
static Step fetch(Settings &s, News &n, int city = -1) {
  const Step joined = join(s);
  if (joined != Step::Ok) return joined;

  esp_sntp_config_t ntp = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
  if (esp_netif_sntp_init(&ntp) == ESP_OK) {
    if (esp_netif_sntp_sync_wait(pdMS_TO_TICKS(8000)) == ESP_OK) n.time = true;
    esp_netif_sntp_deinit();
  }
  constexpr size_t SIZE = 3072;
  static char *const body = (char *)malloc(SIZE);  // PSRAM; only this task
  if (!body) return Step::Sky;
  if (city >= 0 && !stopped()) {  // where he is, home place or not
    float lat, lon;
    city_where(city, lat, lon);
    Report r;
    if (forecast(lat, lon, body, SIZE, r)) { n.city = city; n.there = r; }
  }
  if (!s.place[0]) return n.time ? Step::Ok : Step::Sky;
  if (stopped()) return Step::Sky;

  if (!s.located) {
    char url[384], name[3 * 64 + 1];
    if (!url_text(s.place, name, sizeof name)) return Step::Place;
    snprintf(url, sizeof url, "https://geocoding-api.open-meteo.com/v1/search?count=1&language=en&format=json&name=%s", name);
    if (!get(url, body, SIZE, true)) return Step::Sky;  // Lyon has 4 KB of postcodes, after what we need
    if (!parse_place(body, s)) return Step::Place;
  }
  if (stopped()) return Step::Sky;
  Report r;
  if (!forecast(s.lat, s.lon, body, SIZE, r)) return Step::Sky;
  s.rise = int16_t(r.rise);
  s.set = int16_t(r.set);
  if (time(nullptr) > 1767225600) s.shift = zone_shift(time(nullptr), r.offset);
  n.sky = true;
  n.here = r;
  step_sky = r.sky;
  return Step::Ok;
}

static void tell(News &n, const Settings &s, const Brain *b = nullptr) {
  Hold h;
  cur = s;
  if (b) brain = *b;
  n.brain = brain;
  n.s = s;
  n.settings = true;
  n.time |= fresh && news.time;  // not read yet
  if (fresh && news.sky && !n.sky) { n.sky = true; n.here = news.here; }
  if (fresh && news.city >= 0 && n.city < 0) { n.city = news.city; n.there = news.there; }
  news = n;
  fresh = true;
}

// Nobody keeps him yet: ask the network who would, and move in with the first that answers.
static bool find_hub(Brain &b) {
  esp_netif_ip_info_t me;
  if (!(xEventGroupGetBits(bits) & UP) || esp_netif_get_ip_info(esp_netif_get_handle_from_ifkey("WIFI_STA_DEF"), &me) != ESP_OK)
    return false;
  const int s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (s < 0) return false;
  const int yes = 1;
  const timeval wait = {1, 0};
  setsockopt(s, SOL_SOCKET, SO_BROADCAST, &yes, sizeof yes);
  setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &wait, sizeof wait);
  sockaddr_in all = {};
  all.sin_family = AF_INET;
  all.sin_port = htons(8095);
  all.sin_addr.s_addr = me.ip.addr | ~me.netmask.addr;
  Brain found;
  char code[10] = {};
  bool heard_one = false;
  for (int i = 0; i < 2 && !heard_one && !stopped(); i++) {  // one datagram can be lost
    static const char ask[] = "petstick?1";
    if (sendto(s, ask, sizeof ask - 1, 0, reinterpret_cast<sockaddr *>(&all), sizeof all) < 0) break;
    char got[40], host[16];
    sockaddr_in from = {};
    socklen_t size = sizeof from;
    const int n = recvfrom(s, got, sizeof got, 0, reinterpret_cast<sockaddr *>(&from), &size);
    if (n <= 0 || !inet_ntoa_r(from.sin_addr, host, sizeof host)) continue;
    heard_one = found_reply(got, size_t(n), host, found, code);
  }
  close(s);
  if (!heard_one || desk_pair(found, code) != Paired::Yes) return false;
  ESP_LOGI(TAG, "moved in with %s:%u", found.host, unsigned(found.port));
  b = found;
  return true;
}

static void save() {
  Form f;
  Settings before;
  Brain was;
  { Hold h; f = form; before = cur; was = brain; }
  News n;
  if (f.utc) {  // the phone knows the time, also without internet
    const timeval t = {time_t(f.utc), 0};
    settimeofday(&t, nullptr);
    f.s.shift = zone_shift(f.utc, f.offset);
    n.time = true;
  }
  Step end = f.s.ssid[0] ? fetch(f.s, n) : Step::Ok;
  if (f.brain.host[0] && !f.brain.token[0] && (end == Step::Ok || end == Step::Sky)) {
    const Paired p = desk_pair(f.brain, f.code);
    if (p != Paired::Yes) end = p == Paired::Code ? Step::Code : Step::Brain;
  }
  if (!f.brain.host[0] && f.s.ssid[0]) find_hub(f.brain);
  if (f.brain.host[0] && !f.brain.token[0]) f.brain = was;  // the one that worked
  else if (memcmp(&f.brain, &was, sizeof was)) refused = false;
  if (end == Step::Wifi || end == Step::Pass) {  // keep the network that worked
    memcpy(f.s.ssid, before.ssid, sizeof f.s.ssid);
    memcpy(f.s.pass, before.pass, sizeof f.s.pass);
  }
  if (end == Step::Place) {
    memcpy(f.s.place, before.place, sizeof f.s.place);
    memcpy(f.s.found, before.found, sizeof f.s.found);
    f.s.located = before.located;
  }
  tell(n, f.s, &f.brain);
  ESP_LOGI(TAG, "setup ended with step %d", int(end));
  step = end;
}

// ---- the brain

static uint32_t uptime() { return uint32_t(esp_timer_get_time() / 1000000); }
static bool calling() {  // a line is wanted, and may work
  Hold h;
  return stay && !refused && cur.ssid[0] && brain.token[0];
}
static bool leave() { return uxQueueMessagesWaiting(orders) || !stay || stopped() || !(xEventGroupGetBits(bits) & UP); }
static bool take(Frame what, const Mail &m) {
  static Letter l;
  l.what = what;
  l.m = m;
  return xQueueSend(letters, &l, pdMS_TO_TICKS(1000));
}

static int wait_s;  // before the next call

// ---- the Hub
// Behind the lock, from the loop
static char pet_text[800], news_text[240], tree_text[600];
static uint32_t pet_ver, news_n, tree_ver;
static long pet_cfg_at = -1;
static QueueHandle_t says, heard;
struct Say { char json[2 * SAVE_SIZE + 40]; };  // the longest: his save
static_assert(sizeof(Say::json) <= TELL_MAX, "his save does not fit on the link");
// The network task's own: what this line has had
enum class Told : uint8_t { Moment, Say, Pet, Tree, News, Shot, Chunk, Voice };
static uint8_t *voice;  // the loop's while voice_len is 0, then the task's
static std::atomic<size_t> voice_len;
static size_t voice_off;
static uint32_t voice_at;
static constexpr uint32_t VOICE_KEEP = 20;  // seconds
static Told telling;
static bool hub;  // it said so
static std::atomic<bool> linked;
static int telling_moment;
static uint32_t telling_at, pet_sent, tree_sent, news_sent, shot_done;
static int64_t news_at, shot_at, look_at;
static Shot shot;  // the picture on its way
static int shot_in = -1;
static bool sending;  // it was asked for
static size_t shot_off, shot_step;

static void up() {
  linked = true;
  wait_s = 0;
  hub = sending = false;
  pet_sent = tree_sent = news_sent = shot_done = 0;
  news_at = shot_at = look_at = 0;
  shot_in = -1;
  voice_off = 0;  // from the start again
}
// The oldest picture the server has not said it has.
static void next_shot() {
  static Shot all[SHOTS];
  const int n = roll_list(all);
  shot_in = -1;
  for (int i = 0; i < n; i++)
    if (good(all[i]) && all[i].seq > shot_done && (shot_in < 0 || all[i].seq < shot.seq)) { shot_in = i; shot = all[i]; }
}
static int tell_shot(char *out, size_t cap, bool &binary) {
  const int64_t t = esp_timer_get_time();
  if (sending) {
    static uint8_t piece[CHUNK];
    static Shot all[SHOTS];
    shot_step = std::min(CHUNK, size_t(SHOT_BYTES) - shot_off);
    const bool read = roll_read(shot_in, int(shot_off), piece, int(shot_step));
    if (!read || !roll_list(all) || all[shot_in].seq != shot.seq || cap < CHUNK_HEAD + CHUNK) {  // a newer one took its place
      sending = false;
      shot_in = -1;
      return 0;
    }
    binary = true;
    telling = Told::Chunk;
    return int(shot_chunk(shot.seq, uint32_t(shot_off), piece, shot_step, (uint8_t *)out));
  }
  if (shot_in >= 0) {  // announced: wait for want or have
    if (t - shot_at < 60 * 1000000LL) return 0;
  } else {
    if (t < look_at) return 0;
    look_at = t + 3 * 1000000LL;
    next_shot();
    if (shot_in < 0) return 0;
  }
  telling = Told::Shot;
  return shot_json(shot, out, cap);
}
static int tell_line(char *out, size_t cap, bool &binary) {
  for (int i = 0; i < int(Moment::Count); i++)
    if (const uint32_t at = moments[i]) {
      telling = Told::Moment;
      telling_moment = i;
      telling_at = at;
      return event_json(i, uptime() - at, out, cap);
    }
  if (voice_len && uptime() - voice_at >= VOICE_KEEP) voice_len = 0;  // too old to obey
  if (!hub) return 0;  // AgentChan hears no more than this
  static Say s;
  if (xQueuePeek(says, &s, 0)) {
    telling = Told::Say;
    return int(strlcpy(out, s.json, cap));
  }
  if (const size_t len = voice_len) {
    binary = true;
    telling = Told::Voice;
    return int(voice_piece(voice, len, voice_off, (uint8_t *)out, cap));
  }
  {
    Hold h;
    const size_t len = strlen(pet_text);
    if (len && pet_ver != pet_sent) {
      telling = Told::Pet;
      telling_at = pet_ver;
      if (pet_cfg_at < 0) return int(strlcpy(out, pet_text, cap));
      return snprintf(out, cap, "%.*s,\"cfg_age\":%lu}", int(len - 1), pet_text, (unsigned long)(uptime() - uint32_t(pet_cfg_at)));
    }
    if (tree_text[0] && tree_ver != tree_sent) {
      telling = Told::Tree;
      telling_at = tree_ver;
      return int(strlcpy(out, tree_text, cap));
    }
    if (news_n && (news_n != news_sent || esp_timer_get_time() - news_at > 60 * 1000000LL)) {
      telling = Told::News;
      telling_at = news_n;
      return int(strlcpy(out, news_text, cap));
    }
  }
  return tell_shot(out, cap, binary);
}
static void told() {
  static Say s;
  switch (telling) {
    case Told::Moment: moments[telling_moment].compare_exchange_strong(telling_at, 0); break;  // unless it happened again meanwhile
    case Told::Say: xQueueReceive(says, &s, 0); break;
    case Told::Pet: pet_sent = telling_at; break;
    case Told::Tree: tree_sent = telling_at; break;
    case Told::News: news_sent = telling_at; news_at = esp_timer_get_time(); break;
    case Told::Voice:
      if (voice_off >= voice_len) voice_len = 0;
      break;
    case Told::Shot: shot_at = esp_timer_get_time(); break;
    case Told::Chunk:
      shot_off += shot_step;
      if (shot_off >= size_t(SHOT_BYTES)) { sending = false; shot_at = esp_timer_get_time(); }  // now: have
      break;
  }
}
static void hear(const char *p, size_t len) {
  static HubMsg m;
  if (!read_hub(p, len, m)) return;
  if (m.kind == HubMsg::Hello) hub = true;
  else if (!hub) return;
  else if (m.kind == HubMsg::WantShot) {
    if (shot_in >= 0 && m.n == shot.seq) { sending = true; shot_off = 0; }
  } else if (m.kind == HubMsg::Have) {
    if (shot_in >= 0 && m.n == shot.seq) {
      shot_done = shot.seq;
      shot_in = -1;
      sending = false;
      look_at = 0;
    }
  } else {
    if (m.kind == HubMsg::Tune) {  // so his own page shows it too, and does not post the old one back
      Hold h;
      strlcpy(tune, reinterpret_cast<const char *>(m.data), sizeof tune);
      tune_new = false;
    }
    xQueueSend(heard, &m, pdMS_TO_TICKS(1000));
  }
}
static void keep_line() {  // until it is cut or something else is to be done
  Settings s;
  Brain b;
  { Hold h; s = cur; b = brain; }
  Ended e = Ended::Cut;
  if (join(s, true) == Step::Ok) e = desk_talk(b, {leave, take, tell_line, told, up, hear});
  linked = false;
  if (e == Ended::Refused) refused = true;
  wait_s = e == Ended::Left ? 0 : back_off(wait_s);
  call_at = esp_timer_get_time() + wait_s * 1000000LL;
}

static void net_task(void *) {
  bool ready = false;
  for (Order o;;) {
    const bool call = ready && calling() && !server;
    const bool due = call && esp_timer_get_time() >= call_at;
    if (!xQueueReceive(orders, &o, due ? 0 : pdMS_TO_TICKS(250))) {
      if (due) keep_line();
      else if (!call && radio && !server) radio_off();
      if (ready || !calling()) continue;
      o = {Do::Link, 0};
      pending++;
    }
    if (!ready) {  // on first use: a stick without Wi-Fi never pays for it
      ESP_ERROR_CHECK(esp_netif_init());
      ESP_ERROR_CHECK(esp_event_loop_create_default());
      esp_netif_create_default_wifi_sta();
      ap_if = esp_netif_create_default_wifi_ap();
      wifi_init_config_t c = WIFI_INIT_CONFIG_DEFAULT();
      c.nvs_enable = false;
      ESP_ERROR_CHECK(esp_wifi_init(&c));
      ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
      ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_event, nullptr));
      ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event, nullptr));
      ready = true;
    }
    if (o.what == Do::Link) {  // the radio was not ready yet
    } else if (o.what == Do::Open) {
      xEventGroupClearBits(bits, STOP);
      open_setup(o.code);
    } else if (o.what == Do::Close) {
      close_setup();
      xEventGroupClearBits(bits, STOP);
    } else if (o.what == Do::Save) {
      if (server) save();
    } else if (!server && !stopped()) {
      Settings s;
      { Hold h; s = cur; }
      News n;
      const Step end = fetch(s, n, o.what == Do::Fetch ? o.code : -1);
      Brain b;
      { Hold h; b = brain; }
      const bool moved = !b.host[0] && find_hub(b);
      if (moved) refused = false;
      {  // what changed while it was out stays
        Hold h;
        if (!fetched(cur, s)) n.sky = false;  // that was the old town's weather
        s = cur;
      }
      tell(n, s, moved ? &b : nullptr);
      if (!calling()) radio_off();  // else the line comes back on it
      ESP_LOGI(TAG, "fetch ended with step %d", int(end));
    }
    ESP_LOGI(TAG, "heap: %u free, %u at worst; stack %u", unsigned(esp_get_free_heap_size()),
             unsigned(esp_get_minimum_free_heap_size()), unsigned(uxTaskGetStackHighWaterMark(nullptr)));
    pending--;
  }
}

void net_start(const Settings &s, const Brain &b, const char *song) {
  strlcpy(tune, song, sizeof tune);
  cur = s;
  brain = b;
  bits = xEventGroupCreate();
  orders = xQueueCreate(8, sizeof(Order));
  lock = xSemaphoreCreateMutex();
  letters = xQueueCreate(2, sizeof(Letter));
  says = xQueueCreate(3, sizeof(Say));
  heard = xQueueCreate(4, sizeof(HubMsg));
  for (auto quiet : {"wifi", "wifi_init", "httpd_uri", "httpd_txrx", "httpd_parse"}) esp_log_level_set(quiet, ESP_LOG_ERROR);
  esp_log_level_set("transport_ws", ESP_LOG_NONE);  // its errors print the request, token and all
  configASSERT(xTaskCreatePinnedToCore(net_task, "net", 10240, nullptr, 1, nullptr, 1) == pdPASS);
}
void net_fetch(int city) { order(Do::Fetch, city); }
bool net_linked() { return linked; }
void setup_open(int password) {
  xEventGroupSetBits(bits, STOP);
  order(Do::Open, password);
}
void setup_close() {
  xEventGroupSetBits(bits, STOP);
  order(Do::Close);
}
bool setup_up() { return ap_up; }
bool setup_joined() { return guests > 0; }
Step setup_step() { return step; }
bool net_busy() { return pending > 0; }
bool net_awake() { return pending > 0 || radio || (stay && !refused); }
void net_stay(bool on) {
  if (on && !stay) call_at = 0;  // now, not after the last wait
  stay = on;
}
void net_moment(Moment m) { moments[int(m)] = std::max<uint32_t>(uptime(), 1); }
void net_hub_pet(const char *json, long cfg_at) {
  Hold h;
  pet_cfg_at = cfg_at;
  if (!strcmp(json, pet_text) || strlen(json) >= sizeof pet_text) return;
  strcpy(pet_text, json);
  pet_ver++;
}
void net_hub_news(uint32_t n, const char *json) {
  Hold h;
  news_n = strlen(json) < sizeof news_text ? n : 0;
  if (news_n) strcpy(news_text, json);
}
void net_hub_tree(const char *json) {
  Hold h;
  if (!strcmp(json, tree_text) || strlen(json) >= sizeof tree_text) return;
  strcpy(tree_text, json);
  tree_ver++;
}
void net_hub_say(const char *json) {
  static Say s;  // the loop's
  if (strlcpy(s.json, json, sizeof s.json) < sizeof s.json) xQueueSend(says, &s, 0);
}
uint8_t *net_voice_buf() {
  if (voice_len) return nullptr;
  if (!voice) voice = (uint8_t *)heap_caps_malloc(VOICE_MOST, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
#if CONFIG_IDF_TARGET_ESP32S3
  if (!voice) voice = (uint8_t *)heap_caps_malloc(VOICE_MOST, MALLOC_CAP_8BIT);
#endif
  return voice;
}
void net_voice_send(size_t len) {
  voice_off = 0;
  voice_at = uptime();
  voice_len = len;
}
bool net_voice_lost() {
  if (linked || !voice_len || uptime() - voice_at < VOICE_KEEP) return false;
  voice_len = 0;
  return true;
}
bool net_hub(HubMsg &m) { return xQueueReceive(heard, &m, 0); }
void net_settings(const Settings &s) {
  Hold h;
  cur = s;
}
Frame net_mail(Mail &m) {
  static Letter l;
  if (!xQueueReceive(letters, &l, 0)) return Frame::Other;
  m = l.m;
  return l.what;
}
bool net_tune(char out[TUNE_TEXT]) {
  Hold h;
  if (!tune_new) return false;
  tune_new = false;
  memcpy(out, tune, sizeof tune);
  return true;
}
bool net_news(News &n) {
  Hold h;
  if (!fresh) return false;
  n = news;
  fresh = false;
  return true;
}
