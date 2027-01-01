#include "claude.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_partition.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "nvs.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

extern "C" void ble_store_config_init(void);  // in no header

static const char *TAG = "claude";
static const ble_uuid128_t SERVICE = BLE_UUID128_INIT(0x9e, 0xca, 0xdc, 0x24, 0x0e, 0xe5, 0xa9, 0xe0, 0x93, 0xf3, 0xa3, 0xb5, 0x01, 0x00, 0x40, 0x6e);
static const ble_uuid128_t WRITE = BLE_UUID128_INIT(0x9e, 0xca, 0xdc, 0x24, 0x0e, 0xe5, 0xa9, 0xe0, 0x93, 0xf3, 0xa3, 0xb5, 0x02, 0x00, 0x40, 0x6e);
static const ble_uuid128_t NOTIFY = BLE_UUID128_INIT(0x9e, 0xca, 0xdc, 0x24, 0x0e, 0xe5, 0xa9, 0xe0, 0x93, 0xf3, 0xa3, 0xb5, 0x03, 0x00, 0x40, 0x6e);

static SemaphoreHandle_t lock;  // for what follows: the host task writes, the main loop reads
static Heard &heard = *new Heard();  // on the heap: fixed memory is full
static int64_t beat_at;         // 0: none since it connected
static int bat, volts, level = 1;
static bool plug;
static uint16_t conn = BLE_HS_CONN_HANDLE_NONE;
static bool safe;               // encrypted, by a paired computer
static int64_t since;           // connected
struct Hold { Hold() { xSemaphoreTake(lock, portMAX_DELAY); } ~Hold() { xSemaphoreGive(lock); } };

static bool on;
static char name[16];
static uint8_t own;             // kind of address
static uint16_t tx;
static Reader reader;           // host task only

static void advertise();

// The character's own room in flash.
struct Room : Flash {
  const esp_partition_t *part;
  explicit Room(const esp_partition_t *p) : part(p) {}
  uint32_t size() const override { return part->size; }
  bool erase(uint32_t at) override { return esp_partition_erase_range(part, at, SECTOR) == ESP_OK; }
  bool write(uint32_t at, const void *p, uint32_t n) override { return esp_partition_write(part, at, p, n) == ESP_OK; }
  bool read(uint32_t at, void *p, uint32_t n) override { return esp_partition_read(part, at, p, n) == ESP_OK; }
};
static Pack *pack;
static Player *player;
static bool packs() {  // first on the main task, before Bluetooth starts
  if (pack) return true;
  const esp_partition_t *p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "chars");
  if (!p) return false;  // an old partition table
  Room *room = new Room(p);
  pack = new Pack(*room);
  player = new Player(*room, *pack);
  return true;
}
const PackFace *claude_face(Mood m, float dt) { return packs() ? &player->tick(m, dt) : nullptr; }

// Kept apart from the pet, in its own NVS space: what the computer calls us, and how you answered it.
static struct { char name[24], owner[24]; int32_t appr, deny; } kept;
static void keep_kept() {
  nvs_handle_t h;
  if (nvs_open("claude", NVS_READWRITE, &h)) return;
  if (!nvs_set_blob(h, "me", &kept, sizeof kept)) nvs_commit(h);
  nvs_close(h);
}
static void load_kept() {
  nvs_handle_t h;
  size_t n = sizeof kept;
  if (nvs_open("claude", NVS_READONLY, &h)) return;
  if (nvs_get_blob(h, "me", &kept, &n) || n != sizeof kept) kept = {};
  kept.name[sizeof kept.name - 1] = kept.owner[sizeof kept.owner - 1] = 0;
  nvs_close(h);
}
static bool say(uint16_t c, const char *out, int n) {
  const int most = std::max(20, ble_att_mtu(c) - 3);
  for (int i = 0; i < n; i += most) {
    os_mbuf *m = ble_hs_mbuf_from_flat(out + i, uint16_t(std::min(most, n - i)));
    if (!m || ble_gatts_notify_custom(c, tx, m)) return false;
  }
  return n > 0;
}
static void answer(uint16_t c, const Said &s) {
  char out[384];
  Self me{*kept.name ? kept.name : name, 0, false, unsigned(esp_timer_get_time() / 1000000), unsigned(esp_get_free_heap_size())};
  me.owner = kept.owner;
  me.appr = kept.appr;
  me.deny = kept.deny;
  { Hold h; me.battery = bat; me.usb = plug; me.mv = volts; me.lvl = level; }
  say(c, out, claude_answer(s, me, out, sizeof out));  // lost: it asks again
}
static void line(uint16_t c, const char *p, size_t n) {
  char ack[128];
  if (const int r = pack ? pack->line(p, n, ack, sizeof ack) : 0) { say(c, ack, r); return; }  // a piece of the folder
  Said s;
  if (!claude_line(p, n, s)) return;
  if (s.beat) {
    Hold h;
    heard.last = s;
    beat_at = esp_timer_get_time();
  }
  if (s.time) {
    Hold h;
    heard.time = s.time;
    heard.tz = s.tz;
  }
  if (*s.name && (!strcmp(s.cmd, "name") || !strcmp(s.cmd, "owner"))) {
    char *to = !strcmp(s.cmd, "name") ? kept.name : kept.owner;
    if (strcmp(to, s.name)) {  // only a change is written
      snprintf(to, sizeof kept.name, "%s", s.name);
      keep_kept();
    }
  }
  if (*s.cmd) answer(c, s);
  if (!strcmp(s.cmd, "unpair")) claude_forget();
}
static int access(uint16_t c, uint16_t, ble_gatt_access_ctxt *x, void *) {
  if (x->op != BLE_GATT_ACCESS_OP_WRITE_CHR) return BLE_ATT_ERR_UNLIKELY;
  for (os_mbuf *m = x->om; m; m = SLIST_NEXT(m, om_next))
    reader.feed((const char *)m->om_data, m->om_len, [&](const char *p, size_t n) { line(c, p, n); });
  return 0;
}
static ble_gatt_chr_def chars[3];
static ble_gatt_svc_def services[2];
static bool serve() {
  chars[0].uuid = &WRITE.u;
  chars[0].access_cb = access;
  chars[0].flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP | BLE_GATT_CHR_F_WRITE_ENC | BLE_GATT_CHR_F_WRITE_AUTHEN;
  chars[1].uuid = &NOTIFY.u;
  chars[1].access_cb = access;
  chars[1].flags = BLE_GATT_CHR_F_NOTIFY | BLE_GATT_CHR_F_NOTIFY_INDICATE_ENC | BLE_GATT_CHR_F_NOTIFY_INDICATE_AUTHEN;
  chars[1].val_handle = &tx;
  services[0].type = BLE_GATT_SVC_TYPE_PRIMARY;
  services[0].uuid = &SERVICE.u;
  services[0].characteristics = chars;
  ble_svc_gap_init();
  ble_svc_gatt_init();
  return !ble_gatts_count_cfg(services) && !ble_gatts_add_svcs(services) && !ble_svc_gap_device_name_set(name);
}

static int event(ble_gap_event *e, void *) {
  switch (e->type) {
    case BLE_GAP_EVENT_CONNECT:
      if (e->connect.status) { advertise(); break; }
      reader.n = 0;
      reader.over = false;
      {
        Hold h;
        conn = e->connect.conn_handle;
        since = esp_timer_get_time();
        beat_at = 0;
        safe = false;
      }
      ESP_LOGI(TAG, "a computer is here");
      break;
    case BLE_GAP_EVENT_DISCONNECT:
      {
        Hold h;
        conn = BLE_HS_CONN_HANDLE_NONE;
        heard = Heard();
        beat_at = 0;
        safe = false;
      }
      if (pack) pack->stop();
      ESP_LOGI(TAG, "it left: %d", e->disconnect.reason);
      advertise();
      break;
    case BLE_GAP_EVENT_ADV_COMPLETE:
      advertise();
      break;
    case BLE_GAP_EVENT_ENC_CHANGE: {
      ble_gap_conn_desc d;
      const bool good = !e->enc_change.status && !ble_gap_conn_find(e->enc_change.conn_handle, &d) && d.sec_state.encrypted && d.sec_state.authenticated;
      { Hold h; heard.code = -1; safe = good; }
      if (!good) ble_gap_terminate(e->enc_change.conn_handle, BLE_ERR_REM_USER_CONN_TERM);
      ESP_LOGI(TAG, "%s, %d", good ? "encrypted" : "not paired", e->enc_change.status);
      break;
    }
    case BLE_GAP_EVENT_REPEAT_PAIRING: {  // the computer forgot the stick: again, with a new code
      ble_gap_conn_desc d;
      if (!ble_gap_conn_find(e->repeat_pairing.conn_handle, &d)) ble_store_util_delete_peer(&d.peer_id_addr);
      return BLE_GAP_REPEAT_PAIRING_RETRY;
    }
    case BLE_GAP_EVENT_PASSKEY_ACTION:
      if (e->passkey.params.action == BLE_SM_IOACT_DISP) {
        ble_sm_io io = {};
        io.action = BLE_SM_IOACT_DISP;
        io.passkey = esp_random() % 1000000;
        if (ble_sm_inject_io(e->passkey.conn_handle, &io)) break;
        Hold h;
        heard.code = int(io.passkey);
      }
      break;
    default:
      break;
  }
  return 0;
}
static void advertise() {
  ble_hs_adv_fields f = {}, r = {};
  f.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
  f.uuids128 = &SERVICE;
  f.num_uuids128 = 1;
  f.uuids128_is_complete = 1;
  r.name = (const uint8_t *)name;
  r.name_len = uint8_t(strlen(name));
  r.name_is_complete = 1;
  ble_gap_adv_params p = {};
  p.conn_mode = BLE_GAP_CONN_MODE_UND;
  p.disc_mode = BLE_GAP_DISC_MODE_GEN;
  p.itvl_min = BLE_GAP_ADV_ITVL_MS(200);
  p.itvl_max = BLE_GAP_ADV_ITVL_MS(300);
  int e = ble_gap_adv_set_fields(&f);
  if (!e) e = ble_gap_adv_rsp_set_fields(&r);
  if (!e) e = ble_gap_adv_start(own, nullptr, BLE_HS_FOREVER, &p, event, nullptr);
  if (e && e != BLE_HS_EALREADY && e != BLE_HS_EDISABLED) ESP_LOGE(TAG, "not to be found: %d", e);
}
static void ready() {
  if (ble_hs_util_ensure_addr(0) || ble_hs_id_infer_auto(0, &own)) { ESP_LOGE(TAG, "no address"); return; }
  advertise();
}
// Only a computer that typed the code is remembered. One that paired without it would push the real one out.
static ble_store_write_fn *store;
static int keep(int kind, const ble_store_value *v) {
  const ble_addr_t *who = nullptr;
  switch (kind) {
    case BLE_STORE_OBJ_TYPE_OUR_SEC:
    case BLE_STORE_OBJ_TYPE_PEER_SEC: return v->sec.authenticated ? store(kind, v) : 0;
    case BLE_STORE_OBJ_TYPE_CCCD: who = &v->cccd.peer_addr; break;
    case BLE_STORE_OBJ_TYPE_CSFC: who = &v->csfc.peer_addr; break;
    case BLE_STORE_OBJ_TYPE_PEER_DEV_REC: who = &v->rpa_rec.peer_addr; break;
    default: return store(kind, v);
  }
  ble_store_key k = {};
  ble_store_value known;
  k.sec.peer_addr = *who;
  return ble_hs_cfg.store_read_cb(BLE_STORE_OBJ_TYPE_PEER_SEC, &k, &known) ? 0 : store(kind, v);
}
static void host(void *) {
  nimble_port_run();  // until claude_stop
  nimble_port_freertos_deinit();
}

bool claude_decide_send(const char *id, bool allow) {
  if (!on) return false;
  uint16_t c;
  { Hold h; c = safe ? conn : BLE_HS_CONN_HANDLE_NONE; }
  char out[160];
  if (c == BLE_HS_CONN_HANDLE_NONE || !say(c, out, claude_decide(id, allow, out, sizeof out))) return false;
  (allow ? kept.appr : kept.deny)++;
  keep_kept();
  return true;
}

bool claude_start(int battery, bool usb) {
  if (on) return true;
  if (!lock) lock = xSemaphoreCreateMutex();
  if (!lock) return false;
  uint8_t mac[6] = {};
  esp_read_mac(mac, ESP_MAC_BT);
  snprintf(name, sizeof name, "Claude-%02X%02X", mac[4], mac[5]);
  bat = battery;
  plug = usb;
  heard = Heard();
  load_kept();
  packs();
  reader = Reader{(char *)malloc(CLAUDE_LINE)};
  if (!reader.buf) return false;
  if (const esp_err_t e = nimble_port_init(); e != ESP_OK) {
    ESP_LOGE(TAG, "no Bluetooth: %s", esp_err_to_name(e));
    free(reader.buf);
    return false;
  }
  ble_hs_cfg.sync_cb = ready;
  ble_hs_cfg.reset_cb = [](int why) { ESP_LOGW(TAG, "starts again: %d", why); };
  ble_hs_cfg.store_status_cb = ble_store_util_status_rr;  // full: the oldest computer goes
  ble_hs_cfg.sm_io_cap = BLE_HS_IO_DISPLAY_ONLY;
  ble_hs_cfg.sm_bonding = ble_hs_cfg.sm_mitm = ble_hs_cfg.sm_sc = 1;
  ble_hs_cfg.sm_our_key_dist = ble_hs_cfg.sm_their_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
  if (!serve()) {
    ESP_LOGE(TAG, "no service");
    nimble_port_deinit();
    free(reader.buf);
    return false;
  }
  ble_store_config_init();
  store = ble_hs_cfg.store_write_cb;
  ble_hs_cfg.store_write_cb = keep;
  // it aborts the stick when its stack does not fit, so look first
  if (heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) < CONFIG_BT_NIMBLE_HOST_TASK_STACK_SIZE + 512) {
    ESP_LOGE(TAG, "no room for Bluetooth");
    nimble_port_deinit();
    free(reader.buf);
    return false;
  }
  nimble_port_freertos_init(host);
  ESP_LOGI(TAG, "%s, %u bytes free", name, unsigned(esp_get_free_heap_size()));
  return on = true;
}
void claude_stop() {
  if (!on) return;
  if (nimble_port_stop()) { ESP_LOGE(TAG, "does not stop"); return; }
  nimble_port_deinit();
  free(reader.buf);
  if (pack) pack->stop();
  on = false;
  conn = BLE_HS_CONN_HANDLE_NONE;
  beat_at = 0;
  heard = Heard();
  ESP_LOGI(TAG, "off, %u bytes free", unsigned(esp_get_free_heap_size()));
}
bool claude_on() { return on; }
Heard claude_heard() {
  if (!on) return Heard();
  Hold h;
  Heard r = heard;
  r.age = beat_at ? (esp_timer_get_time() - beat_at) / 1e6 : -1;
  return r;
}
void claude_tick(int battery, bool usb, int mv, int lvl) {
  if (!on) return;
  uint16_t c;
  {
    Hold h;
    bat = battery;
    plug = usb;
    volts = mv;
    level = lvl;
    c = conn != BLE_HS_CONN_HANDLE_NONE && !safe && esp_timer_get_time() - since > 60000000 ? conn : BLE_HS_CONN_HANDLE_NONE;
  }
  if (c != BLE_HS_CONN_HANDLE_NONE) ble_gap_terminate(c, BLE_ERR_REM_USER_CONN_TERM);  // one that never pairs keeps others out
}
void claude_forget() { if (on) ble_store_clear(); }
