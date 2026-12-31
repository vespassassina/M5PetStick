#include "radio.h"
#include "../core/radar.h"
#include "board.h"
#include <cstring>
#include "esp_log.h"
#include "esp_now.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

static const char *TAG = "radio";
static QueueHandle_t rx_q = nullptr;
static bool espnow_ready = false;
static const uint8_t BCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

static void on_espnow_recv(const esp_now_recv_info_t *, const uint8_t *data, int len) {
  if (!rx_q || !data || len <= 0) return;
  BeamPacket p{};
  if (beam_decode(data, size_t(len), p)) {
    xQueueSend(rx_q, &p, 0);
  }
}

void radio_espnow_init() {
  if (espnow_ready) return;
  if (!rx_q) rx_q = xQueueCreate(4, sizeof(BeamPacket));
  if (esp_now_init() != ESP_OK) return;
  esp_now_register_recv_cb(on_espnow_recv);
  esp_now_peer_info_t peer = {};
  std::memcpy(peer.peer_addr, BCAST, 6);
  peer.channel = 0;
  peer.encrypt = false;
  esp_now_add_peer(&peer);
  espnow_ready = true;
  ESP_LOGI(TAG, "ESP-NOW beam ready");
}

bool radio_beam_send(const BeamPacket &p) {
  if (!espnow_ready) radio_espnow_init();
  if (!espnow_ready) return false;
  uint8_t wire[48] = {};
  const size_t n = beam_encode(p, wire);
  if (n == 0) return false;
  ir_send_nec(0x00FF0DF2u);  // brief GPIO19 IR LED hardware blink feedback
  return esp_now_send(BCAST, wire, n) == ESP_OK;
}

bool radio_beam_poll(BeamPacket &out) {
  return rx_q && xQueueReceive(rx_q, &out, 0) == pdTRUE;
}

int radio_radar_scan(uint32_t *out_hashes, int max_count) {
  if (!out_hashes || max_count <= 0) return 0;
  wifi_scan_config_t cfg = {};
  cfg.scan_type = WIFI_SCAN_TYPE_PASSIVE;
  cfg.scan_time.passive = 120;
  if (esp_wifi_scan_start(&cfg, true) != ESP_OK) return 0;
  uint16_t n = 0;
  esp_wifi_scan_get_ap_num(&n);
  if (n == 0) return 0;
  uint16_t take = n > 16 ? 16 : n;
  wifi_ap_record_t recs[16];
  if (esp_wifi_scan_get_ap_records(&take, recs) != ESP_OK) return 0;
  int written = 0;
  for (int i = 0; i < take && written < max_count; i++) {
    out_hashes[written++] = bssid_hash(recs[i].bssid);  // hash immediately, discard raw MAC/SSID
  }
  return written;
}
