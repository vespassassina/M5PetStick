#include "desk.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_transport.h"
#include "esp_transport_ssl.h"
#include "esp_transport_tcp.h"
#include "esp_transport_ws.h"
#include "web.h"

static const char *TAG = "desk";

Paired desk_pair(Brain &b, const char *code) {
  char body[32], reply[512];
  const int len = snprintf(body, sizeof body, "{\"code\":\"%s\"}", code);
  esp_http_client_config_t c = {};
  c.host = b.host;
  c.port = b.port;
  c.path = "/api/desk/pair";
  c.transport_type = b.tls ? HTTP_TRANSPORT_OVER_SSL : HTTP_TRANSPORT_OVER_TCP;
  c.crt_bundle_attach = esp_crt_bundle_attach;
  c.method = HTTP_METHOD_POST;
  c.timeout_ms = 8000;
  c.disable_auto_redirect = true;
  c.user_agent = "M5PetStick";
  esp_http_client_handle_t h = esp_http_client_init(&c);
  if (!h) return Paired::Gone;
  esp_http_client_set_header(h, "Content-Type", "application/json");
  int status = 0, n = 0;
  if (esp_http_client_open(h, len) == ESP_OK && esp_http_client_write(h, body, len) == len && esp_http_client_fetch_headers(h) >= 0) {
    status = esp_http_client_get_status_code(h);
    n = esp_http_client_read_response(h, reply, sizeof reply);
  }
  esp_http_client_cleanup(h);
  const bool ok = status == 200 && n > 0 && pair_reply(reply, n, b);
  memset(reply, 0, sizeof reply);  // the token was in it
  ESP_LOGI(TAG, "pairing: status %d, %s", status, ok ? "paired" : "not paired");
  return ok ? Paired::Yes : status == 400 || status == 429 ? Paired::Code : Paired::Gone;
}

// The library scrambles the text in place: give it memory of our own, never a constant in flash.
static bool send(esp_transport_handle_t ws, char *text, int len, bool binary = false) {
  const int op = binary ? WS_TRANSPORT_OPCODES_BINARY : WS_TRANSPORT_OPCODES_TEXT;
  return esp_transport_ws_send_raw(ws, ws_transport_opcodes_t(op | WS_TRANSPORT_OPCODES_FIN), text, len, 2000) == len;
}

// Only the start of a message is kept, however long it is: it holds more than fits on the stick.
static Ended talk(esp_transport_handle_t ws, const Line &l) {
  constexpr int SIZE = 4096 + 512;  // the end is a bin
  static char *const buf = (char *)malloc(SIZE);  // PSRAM
  if (!buf) return Ended::Cut;
  constexpr int KEEP = 4096;
  static Mail m;
  constexpr int64_t QUIET = 70 * 1000000LL;  // the brain pings every 25 s
  int have = 0, got = 0;
  int64_t heard = esp_timer_get_time();
  for (;;) {
    if (l.leave()) return Ended::Left;
    static char out[TELL_MAX];
    for (int k = 0; k < 16; k++) {  // a few at a time: a picture must not stop the listening
      bool binary = false;
      const int n = l.tell(out, sizeof out, binary);
      if (!n) break;
      if (!send(ws, out, n, binary)) return Ended::Cut;
      l.told();
    }
    const int ready = esp_transport_poll_read(ws, 200);
    if (ready < 0 || esp_timer_get_time() - heard > QUIET) return Ended::Cut;
    if (!ready) continue;
    const bool full = have >= KEEP;
    const int n = esp_transport_read(ws, full ? buf + KEEP : buf + have, full ? SIZE - KEEP : KEEP - have, 2000);
    if (n < 0) return Ended::Cut;
    if (!n) continue;  // the socket's own business
    heard = esp_timer_get_time();
    if (!full) have += n;
    got += n;
    if (got < esp_transport_ws_get_read_payload_len(ws)) continue;
    got = 0;
    if (!esp_transport_ws_get_fin_flag(ws)) continue;
    const bool cut = have == KEEP;
    const Frame f = read_frame(buf, have, m, cut);
    if (f == Frame::Other && !cut) l.hear(buf, have);
    have = 0;
    if (f == Frame::Ping) {
      char pong[] = "{\"type\":\"pong\"}";
      if (!send(ws, pong, sizeof pong - 1)) return Ended::Cut;
    } else if (f != Frame::Other && l.take(f, m)) {
      char id[sizeof m.id * 6 + 3];
      char ack[sizeof id + 32];
      if (!json_text(m.id, id, sizeof id)) continue;
      const int len = snprintf(ack, sizeof ack, "{\"type\":\"ack\",\"id\":%s}", id);
      if (!send(ws, ack, len)) return Ended::Cut;
    }
  }
}

Ended desk_talk(const Brain &b, const Line &l) {
  esp_transport_handle_t parent = b.tls ? esp_transport_ssl_init() : esp_transport_tcp_init();
  if (!parent) return Ended::Cut;
  if (b.tls) esp_transport_ssl_crt_bundle_attach(parent, esp_crt_bundle_attach);
  Ended end = Ended::Cut;
  if (esp_transport_handle_t ws = esp_transport_ws_init(parent)) {
    char auth[sizeof b.token + 32];
    snprintf(auth, sizeof auth, "Authorization: Bearer %s\r\n", b.token);
    esp_transport_ws_config_t c = {};
    c.ws_path = "/ws/desk";
    c.user_agent = "M5PetStick";
    c.headers = auth;
    const bool set = esp_transport_ws_set_config(ws, &c) == ESP_OK;
    memset(auth, 0, sizeof auth);
    if (set && esp_transport_connect(ws, b.host, b.port, 5000) == 0) {
      ESP_LOGI(TAG, "connected");
      l.up();
      end = talk(ws, l);
    } else if (esp_transport_ws_get_upgrade_request_status(ws) == 401) end = Ended::Refused;
    ESP_LOGI(TAG, "%s", end == Ended::Left ? "left" : end == Ended::Refused ? "refused: pair again" : "cut");
    esp_transport_close(ws);
    esp_transport_destroy(ws);
  }
  esp_transport_destroy(parent);
  return end;
}
