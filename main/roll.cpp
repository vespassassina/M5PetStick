#include "roll.h"
#include <algorithm>
#include <cstring>
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_partition.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static const char *TAG = "roll";
constexpr int SECTOR = 4096;
static const esp_partition_t *film;
static SemaphoreHandle_t lock;
static Shot shots[SHOTS];   // the headers, as in flash
static uint8_t *waiting;    // the picture being written; null without PSRAM
static const uint8_t *source;
static Shot fresh;
static int slot = -1, sector;
static esp_partition_mmap_handle_t map;
static bool mapped;

static void set(int i, const Shot &s) {
  xSemaphoreTake(lock, portMAX_DELAY);
  shots[i] = s;
  xSemaphoreGive(lock);
}
void roll_init() {
  lock = xSemaphoreCreateMutex();
  configASSERT(lock);
  film = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "photos");
  waiting = (uint8_t *)heap_caps_malloc(SHOT_BYTES, MALLOC_CAP_SPIRAM);
  if (film && film->size < uint32_t(SHOTS) * SHOT_SLOT) film = nullptr;
  if (!film) { ESP_LOGE(TAG, "no film: no pictures"); return; }
  for (int i = 0; i < SHOTS; i++)
    if (esp_partition_read(film, i * SHOT_SLOT, &shots[i], sizeof(Shot)) != ESP_OK) shots[i] = {};
  ESP_LOGI(TAG, "%d pictures of %d", roll_count(), SHOTS);
}
int roll_count() { return film ? shot_count(shots, SHOTS) : 0; }
bool roll_put(const uint16_t *pixels, Shot s) {
  if (!film) return false;
  while (roll_step()) {}
  const int to = shot_slot(shots, SHOTS, Snap(s.who));
  if (to < 0) return false;
  s.seq = shot_next(shots, SHOTS);
  seal(s);
  fresh = s;
  // No room for a copy: the picture goes to flash at once, straight from the screen.
  source = waiting ? waiting : (const uint8_t *)pixels;
  if (waiting) memcpy(waiting, pixels, SHOT_BYTES);
  slot = to;
  sector = 0;
  set(slot, {});
  if (!waiting) while (roll_step()) {}
  return true;
}
bool roll_step() {  // one sector at a time, so he keeps moving. The header goes last: a cut leaves an empty slot
  if (slot < 0) return false;
  const int at = slot * SHOT_SLOT, from = std::max(sector * SECTOR, SHOT_PIXELS), to = std::min((sector + 1) * SECTOR, SHOT_PIXELS + SHOT_BYTES);
  esp_err_t e = ESP_OK;
  if (from < to) {
    e = esp_partition_erase_range(film, at + sector * SECTOR, SECTOR);
    if (e == ESP_OK) e = esp_partition_write(film, at + from, source + from - SHOT_PIXELS, to - from);
    sector++;
    if (e == ESP_OK) return true;
  } else {
    e = esp_partition_write(film, at, &fresh, sizeof fresh);
    if (e == ESP_OK) { set(slot, fresh); ESP_LOGI(TAG, "picture %u in slot %d", unsigned(fresh.seq), slot); }
  }
  if (e != ESP_OK) ESP_LOGE(TAG, "picture not kept: %s", esp_err_to_name(e));
  slot = -1;
  return false;
}
const uint16_t *roll_open(int nth, Shot &s) {
  if (mapped) esp_partition_munmap(map);
  mapped = false;
  const int i = film ? shot_nth(shots, SHOTS, nth) : -1;
  if (i < 0) return nullptr;
  const void *p;
  if (esp_partition_mmap(film, i * SHOT_SLOT, SHOT_SLOT, ESP_PARTITION_MMAP_DATA, &p, &map) != ESP_OK) return nullptr;
  mapped = true;
  s = shots[i];
  return (const uint16_t *)((const uint8_t *)p + SHOT_PIXELS);
}
int roll_list(Shot *out) {
  if (!film) return 0;
  xSemaphoreTake(lock, portMAX_DELAY);
  memcpy(out, shots, sizeof shots);
  xSemaphoreGive(lock);
  return SHOTS;
}
bool roll_read(int i, int at, void *out, int n) {
  if (!film || i < 0 || i >= SHOTS || at < 0 || n < 0 || at + n > SHOT_BYTES) return false;
  xSemaphoreTake(lock, portMAX_DELAY);
  const bool there = good(shots[i]);
  xSemaphoreGive(lock);
  return there && esp_partition_read(film, i * SHOT_SLOT + SHOT_PIXELS + at, out, n) == ESP_OK;
}
