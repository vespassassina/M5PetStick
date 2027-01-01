// The ESP32-S3 boards, Cardputer ADV and StickS3, over M5Stack's M5Unified.
// One firmware for both: the library tells them apart at start. Untested on hardware.
#include "board.h"
#include <M5Unified.h>
#include <sys/time.h>
#include <algorithm>
#include <cstring>
#include <ctime>
#include <mutex>
#include "cardputer.h"
#include "driver/ledc.h"
#include "driver/usb_serial_jtag.h"
#include "esp_rom_sys.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static bool cardputer() { return M5.getBoard() == m5::board_t::board_M5CardputerADV; }

// ---- buttons and keyboard

constexpr uint8_t KB = 0x34;  // TCA8418
constexpr uint32_t KB_HZ = 400000;
constexpr gpio_num_t PIN_KB_INT = GPIO_NUM_11;
static Keys keys;
// A tap can start and end between two pictures: it stays until it has been seen.
static uint8_t latched;
static int64_t seen[3];

static void keyboard_init() {
  M5.In_I2C.writeRegister8(KB, 0x1D, 0x7F, KB_HZ);  // rows R0-R6
  M5.In_I2C.writeRegister8(KB, 0x1E, 0xFF, KB_HZ);  // columns C0-C7
  M5.In_I2C.writeRegister8(KB, 0x1F, 0x00, KB_HZ);
  for (int i = 0; i < 16 && M5.In_I2C.readRegister8(KB, 0x04, KB_HZ); i++) {}  // what was typed before
  M5.In_I2C.writeRegister8(KB, 0x02, 0x1F, KB_HZ);
  M5.In_I2C.writeRegister8(KB, 0x01, 0x01, KB_HZ);  // interrupt on a key
}

static void poll() {
  static int64_t at = -10000;
  const int64_t now = esp_timer_get_time();
  if (now - at < 5000) return;
  at = now;
  M5.update();
  if (!cardputer()) {
    if (M5.BtnPWR.wasClicked()) latched |= KEY_C;  // the power button is the third one
    return;
  }
  bool got = false;
  for (int i = 0; i < 16; i++) {
    const uint8_t e = M5.In_I2C.readRegister8(KB, 0x04, KB_HZ);
    if (!e) break;
    key_event(keys, e);
    latched |= key_buttons(keys);
    got = true;
  }
  if (got) M5.In_I2C.writeRegister8(KB, 0x02, 0x01, KB_HZ);
}

bool pressed(gpio_num_t pin) {
  poll();
  const int i = pin == PIN_A ? 0 : pin == PIN_B ? 1 : 2;
  const uint8_t bit = uint8_t(1 << i);  // KEY_A, KEY_B, KEY_C
  bool down = (key_buttons(keys) & bit) != 0;
  if (pin == PIN_A) down |= M5.BtnA.isPressed();
  if (pin == PIN_B && !cardputer()) down |= M5.BtnB.isPressed();
  if (latched & bit) {
    const int64_t now = esp_timer_get_time();
    down = true;
    if (!seen[i]) seen[i] = now;
    else if (now - seen[i] > 50000) latched &= ~bit, seen[i] = 0;
  }
  return down;
}

// ---- screen

void screen_show(uint16_t *fb) { M5.Display.pushImage(0, 0, W, H, reinterpret_cast<const lgfx::rgb565_t *>(fb)); }
void screen_light(int level) {
  static const uint8_t duty[] = {0, 64, 128, 255};
  M5.Display.setBrightness(duty[level]);
}
void screen_power(bool on) {
  if (on) M5.Display.wakeup();
  else {
    M5.Display.setBrightness(0);
    M5.Display.sleep();
  }
}

// ---- motion

bool motion(float g[3]) {
  if (!M5.Imu.getAccel(&g[0], &g[1], &g[2])) return false;
  const uint8_t k = key_buttons(keys);  // the arrows tilt too
  if (k & KEY_LEFT) g[1] = -.7f;
  if (k & KEY_RIGHT) g[1] = .7f;
  return true;
}

// ---- clock: no chip for it. The system's, set by Wi-Fi or the computer, and lost with the power.

void rtc_set(int64_t winter) {
  const timeval t = {time_t(winter - 3600), 0};
  settimeofday(&t, nullptr);
}
int64_t rtc_read() {
  const time_t t = time(nullptr);
  return t > 1767225600 ? int64_t(t) + 3600 : 0;  // 2026: before that nobody has said
}

// ---- power

bool usb_line() { return usb_serial_jtag_is_connected() || M5.Power.getVBUSVoltage() > 4000; }
int battery_mv() {
  const int mv = M5.Power.getBatteryVoltage();
  return mv > 0 ? mv : 0;
}

void light_sleep(int ms) {
  gpio_num_t pins[2] = {GPIO_NUM_11, GPIO_NUM_12};  // StickS3; its power button only shows after the timer
  if (cardputer()) pins[0] = GPIO_NUM_0, pins[1] = PIN_KB_INT;
  for (auto p : pins) {
    if (!gpio_get_level(p)) gpio_wakeup_disable(p);  // else it would not sleep at all
    else gpio_wakeup_enable(p, GPIO_INTR_LOW_LEVEL);
  }
  esp_sleep_enable_gpio_wakeup();
  esp_sleep_enable_timer_wakeup(ms * 1000LL);
  esp_light_sleep_start();
}

// ---- sound: speaker and microphone share one line, so only one is on at a time

static std::mutex audio;
static int64_t quiet_from;
static bool sounding;

constexpr int MIC_N = 1024, MIC_BUFS = 3;
static int16_t mic_buf[MIC_BUFS][MIC_N];
static int mic_w, mic_r, mic_queued, mic_ready, mic_at;

void tone_on(int hz) {
  std::lock_guard<std::mutex> hold(audio);
  if (M5.Mic.isRunning()) {
    M5.Mic.end();
    mic_w = mic_r = mic_queued = mic_ready = mic_at = 0;
  }
  if (!M5.Speaker.isRunning()) M5.Speaker.begin();
  sounding = true;
  M5.Speaker.tone(float(hz));
}
void tone_off() {
  std::lock_guard<std::mutex> hold(audio);
  M5.Speaker.stop();
  sounding = false;
  quiet_from = esp_timer_get_time();
}

int mic_read(int16_t *buf, int max_samples) {
  if (!buf || max_samples <= 0) return 0;
  std::lock_guard<std::mutex> hold(audio);
  if (sounding || esp_timer_get_time() - quiet_from < 200000) return 0;  // between two notes
  if (!M5.Mic.isRunning()) {
    M5.Speaker.end();
    if (!M5.Mic.begin()) return 0;
  }
  for (int busy = int(M5.Mic.isRecording()); mic_queued > busy; mic_queued--) mic_ready++;
  while (mic_queued < 2 && mic_queued + mic_ready < MIC_BUFS) {
    if (!M5.Mic.record(mic_buf[mic_w], MIC_N, 16000)) break;
    mic_w = (mic_w + 1) % MIC_BUFS;
    mic_queued++;
  }
  if (!mic_ready) return 0;
  const int n = std::min(max_samples, MIC_N - mic_at);
  memcpy(buf, mic_buf[mic_r] + mic_at, size_t(n) * sizeof *buf);
  mic_at += n;
  if (mic_at == MIC_N) {
    mic_at = 0;
    mic_r = (mic_r + 1) % MIC_BUFS;
    mic_ready--;
  }
  return n;
}

// ---- infrared

static gpio_num_t ir_pin() { return cardputer() ? GPIO_NUM_44 : GPIO_NUM_46; }
static void ir_init() {
  ledc_timer_config_t t = {};
  t.speed_mode = LEDC_LOW_SPEED_MODE;
  t.duty_resolution = LEDC_TIMER_8_BIT;
  t.timer_num = LEDC_TIMER_2;
  t.freq_hz = 38000;
  t.clk_cfg = LEDC_AUTO_CLK;
  ESP_ERROR_CHECK(ledc_timer_config(&t));
  ledc_channel_config_t c = {};
  c.gpio_num = ir_pin();
  c.speed_mode = LEDC_LOW_SPEED_MODE;
  c.channel = LEDC_CHANNEL_2;
  c.timer_sel = LEDC_TIMER_2;
  ESP_ERROR_CHECK(ledc_channel_config(&c));
}
static void ir_mark(int us) {
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2, 85);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2);
  esp_rom_delay_us(us);
  ledc_stop(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2, 0);
}
void ir_send_nec(uint32_t frame) {
  ir_mark(9000);
  esp_rom_delay_us(4500);
  for (int i = 0; i < 32; i++) {
    ir_mark(560);
    esp_rom_delay_us((frame >> i) & 1u ? 1690 : 560);
  }
  ir_mark(560);
}

// ---- Grove port

constexpr uint32_t GROVE_HZ = 100000;
static bool grove_sht, grove_nfc;

static void grove_init() {
  static bool found[120];
  if (!M5.Ex_I2C.begin()) return;
  M5.Ex_I2C.scanID(found, GROVE_HZ);
  grove_sht = found[0x44];  // SHT30 / SHT40 (ENV III / IV)
  grove_nfc = found[0x28];  // MFRC522 / WS1850S (M5Stack RFID2)
}

bool grove_env_read(float &temp_c, float &hum_pct, float &hpa) {
  if (!grove_sht) return false;
  const uint8_t cmd[2] = {0x2C, 0x06};
  uint8_t r[6] = {};
  bool ok = M5.Ex_I2C.start(0x44, false, GROVE_HZ) && M5.Ex_I2C.write(cmd, 2);
  if (!M5.Ex_I2C.stop() || !ok) return false;
  vTaskDelay(pdMS_TO_TICKS(16));
  ok = M5.Ex_I2C.start(0x44, true, GROVE_HZ) && M5.Ex_I2C.read(r, 6);
  if (!M5.Ex_I2C.stop() || !ok) return false;
  temp_c = -45.f + 175.f * float((r[0] << 8) | r[1]) / 65535.f;
  hum_pct = 100.f * float((r[3] << 8) | r[4]) / 65535.f;
  hpa = 1013.f;
  return true;
}

int grove_nfc_poll(uint8_t uid[10]) {
  if (!grove_nfc || !uid) return 0;
  uint8_t lvl = 0;
  if (!M5.Ex_I2C.readRegister(0x28, 0x0A, &lvl, 1, GROVE_HZ)) return 0;
  lvl &= 0x7F;
  if (lvl < 4 || lvl > 10) return 0;
  return M5.Ex_I2C.readRegister(0x28, 0x09, uid, lvl, GROVE_HZ) ? int(lvl) : 0;
}

// ---- start

void board_init() {
  auto cfg = M5.config();
  cfg.clear_display = true;
  M5.begin(cfg);
  M5.Display.setRotation(1);
  M5.Speaker.setVolume(128);
  if (cardputer()) keyboard_init();
  grove_init();
  ir_init();
}
