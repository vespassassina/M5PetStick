// M5StickC Plus2: screen, buttons, motion, clock, buzzer, saving.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <ctime>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "game.h"
#include "nvs.h"
#include "nvs_flash.h"

#define PIN_HOLD GPIO_NUM_4   // keeps the power on
#define PIN_A GPIO_NUM_37
#define PIN_B GPIO_NUM_39
#define PIN_BUZZ GPIO_NUM_2
#define PIN_BL GPIO_NUM_27

static SemaphoreHandle_t sent;
static bool on_sent(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t *, void *) {
  BaseType_t woken = pdFALSE;
  xSemaphoreGiveFromISR(sent, &woken);
  return woken == pdTRUE;
}

static esp_lcd_panel_handle_t screen_init() {
  spi_bus_config_t bus = {};
  bus.mosi_io_num = 15;
  bus.sclk_io_num = 13;
  bus.miso_io_num = bus.quadwp_io_num = bus.quadhd_io_num = -1;
  bus.max_transfer_sz = W * H * 2;
  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
  esp_lcd_panel_io_spi_config_t io_cfg = {};
  io_cfg.cs_gpio_num = GPIO_NUM_5;
  io_cfg.dc_gpio_num = GPIO_NUM_14;
  io_cfg.pclk_hz = 40 * 1000 * 1000;
  io_cfg.lcd_cmd_bits = io_cfg.lcd_param_bits = 8;
  io_cfg.trans_queue_depth = 4;
  io_cfg.on_color_trans_done = on_sent;
  esp_lcd_panel_io_handle_t io;
  ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &io_cfg, &io));
  esp_lcd_panel_dev_config_t cfg = {};
  cfg.reset_gpio_num = GPIO_NUM_12;
  cfg.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
  cfg.bits_per_pixel = 16;
  esp_lcd_panel_handle_t panel;
  ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io, &cfg, &panel));
  esp_lcd_panel_reset(panel);
  esp_lcd_panel_init(panel);
  esp_lcd_panel_invert_color(panel, true);
  esp_lcd_panel_swap_xy(panel, true);   // landscape, USB on the right
  esp_lcd_panel_mirror(panel, true, false);
  esp_lcd_panel_set_gap(panel, 40, 53);
  esp_lcd_panel_disp_on_off(panel, true);
  return panel;
}

static i2c_master_dev_handle_t imu, rtc;
static void i2c_init() {
  i2c_master_bus_config_t bus = {};
  bus.i2c_port = I2C_NUM_0;
  bus.sda_io_num = GPIO_NUM_21;
  bus.scl_io_num = GPIO_NUM_22;
  bus.clk_source = I2C_CLK_SRC_DEFAULT;
  bus.flags.enable_internal_pullup = true;
  i2c_master_bus_handle_t h;
  ESP_ERROR_CHECK(i2c_new_master_bus(&bus, &h));
  i2c_device_config_t dev = {};
  dev.scl_speed_hz = 400000;
  dev.device_address = 0x68;  // MPU6886
  ESP_ERROR_CHECK(i2c_master_bus_add_device(h, &dev, &imu));
  dev.device_address = 0x51;  // BM8563
  ESP_ERROR_CHECK(i2c_master_bus_add_device(h, &dev, &rtc));
}
static bool wr(i2c_master_dev_handle_t d, uint8_t reg, uint8_t v) {
  uint8_t b[2] = {reg, v};
  return i2c_master_transmit(d, b, 2, 100) == ESP_OK;
}
static bool rd(i2c_master_dev_handle_t d, uint8_t reg, uint8_t *out, size_t n) {
  return i2c_master_transmit_receive(d, &reg, 1, out, n, 100) == ESP_OK;
}

static int bcd(uint8_t v) { return (v >> 4) * 10 + (v & 15); }
static uint8_t to_bcd(int v) { return (v / 10) << 4 | v % 10; }

// Seconds from the clock chip. A clock that lost power is set to the build time.
static time_t rtc_read() {
  uint8_t r[7];
  if (!rd(rtc, 0x02, r, 7)) return 0;
  if (r[0] & 0x80) {
    char mon[4];
    struct tm b = {};
    sscanf(__DATE__, "%3s %d %d", mon, &b.tm_mday, &b.tm_year);
    sscanf(__TIME__, "%d:%d:%d", &b.tm_hour, &b.tm_min, &b.tm_sec);
    b.tm_mon = (strstr("JanFebMarAprMayJunJulAugSepOctNovDec", mon) - "JanFebMarAprMayJunJulAugSepOctNovDec") / 3;
    b.tm_year -= 1900;
    uint8_t w[8] = {0x02, to_bcd(b.tm_sec), to_bcd(b.tm_min), to_bcd(b.tm_hour),
                    to_bcd(b.tm_mday), 0, to_bcd(b.tm_mon + 1), to_bcd(b.tm_year % 100)};
    i2c_master_transmit(rtc, w, sizeof w, 100);
    return mktime(&b);
  }
  struct tm t = {};
  t.tm_sec = bcd(r[0] & 0x7f);
  t.tm_min = bcd(r[1] & 0x7f);
  t.tm_hour = bcd(r[2] & 0x3f);
  t.tm_mday = bcd(r[3] & 0x3f);
  t.tm_mon = bcd(r[5] & 0x1f) - 1;
  t.tm_year = bcd(r[6]) + 100;
  return mktime(&t);
}

struct Save { uint8_t version, species; float hunger; int64_t when; };
static void save(const Game &g) {
  nvs_handle_t n;
  if (nvs_open("pet", NVS_READWRITE, &n) != ESP_OK) return;
  if (g.screen == Screen::Eggs) {
    nvs_erase_all(n);
  } else {
    Save s = {1, (uint8_t)g.species, g.hunger, (int64_t)rtc_read()};
    nvs_set_blob(n, "s", &s, sizeof s);
  }
  nvs_commit(n);
  nvs_close(n);
}
static void load(Game &g) {
  nvs_handle_t n;
  if (nvs_open("pet", NVS_READONLY, &n) != ESP_OK) return;
  Save s;
  size_t len = sizeof s;
  if (nvs_get_blob(n, "s", &s, &len) == ESP_OK && len == sizeof s && s.version == 1 && s.species < 3) {
    g.screen = Screen::Island;
    g.species = s.species;
    g.hunger = s.hunger;
    time_t now = rtc_read();
    if (now && s.when) elapse(g, (float)(now - s.when));
  }
  nvs_close(n);
}

static int beep_frames;
static void beep(int hz, int frames) {
  ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, hz);
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 128);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
  beep_frames = frames;
}
static void buzzer_init() {
  ledc_timer_config_t t = {};
  t.speed_mode = LEDC_LOW_SPEED_MODE;
  t.duty_resolution = LEDC_TIMER_10_BIT;
  t.timer_num = LEDC_TIMER_0;
  t.freq_hz = 1000;
  t.clk_cfg = LEDC_AUTO_CLK;
  ledc_timer_config(&t);
  ledc_channel_config_t c = {};
  c.gpio_num = PIN_BUZZ;
  c.speed_mode = LEDC_LOW_SPEED_MODE;
  c.channel = LEDC_CHANNEL_0;
  c.timer_sel = LEDC_TIMER_0;
  ledc_channel_config(&c);
}

extern "C" void app_main() {
  gpio_set_direction(PIN_HOLD, GPIO_MODE_OUTPUT);
  gpio_set_level(PIN_HOLD, 1);
  for (auto p : {PIN_A, PIN_B}) gpio_set_direction(p, GPIO_MODE_INPUT);  // board has pull-ups
  esp_err_t e = nvs_flash_init();
  if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    nvs_flash_erase();
    nvs_flash_init();
  }
  sent = xSemaphoreCreateBinary();
  auto panel = screen_init();
  i2c_init();
  wr(imu, 0x6B, 0x00);  // wake
  wr(imu, 0x1C, 0x10);  // +-8 g
  buzzer_init();
  auto *fb = (uint16_t *)heap_caps_malloc(W * H * 2, MALLOC_CAP_DMA);
  configASSERT(fb);

  static Game g;
  load(g);
  gpio_set_direction(PIN_BL, GPIO_MODE_OUTPUT);

  Input in;
  int64_t last = esp_timer_get_time(), saved = last, active = last;
  bool lit = true, swallow = false;
  int hour_tick = 0;
  TickType_t wake = xTaskGetTickCount();
  for (;;) {
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(50));
    int64_t now = esp_timer_get_time();
    float dt = (now - last) / 1e6f;
    last = now;
    in.a = !gpio_get_level(PIN_A);
    in.b = !gpio_get_level(PIN_B);
    uint8_t r[6];
    in.shake = false;
    in.tilt = 0;
    if (rd(imu, 0x3B, r, 6)) {
      float a[3];
      for (int i = 0; i < 3; i++) a[i] = (int16_t)(r[i * 2] << 8 | r[i * 2 + 1]) / 4096.f;
      in.shake = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]) > 2.0f;
      // Landscape: the board's Y axis runs left-right. Sign to confirm on the device.
      float tl = -a[1];
      in.tilt = std::fabs(tl) > .25f ? std::fmax(-1.f, std::fmin(1.f, tl * 1.5f)) : 0;
    }
    if (hour_tick-- <= 0) {
      time_t t = rtc_read();
      if (t) in.hour = localtime(&t)->tm_hour;
      hour_tick = 200;
    }
    if (in.a || in.b || in.shake) {
      if (!lit) swallow = true;  // the waking press does nothing else
      active = now;
      lit = true;
    }
    if (!in.a && !in.b) swallow = false;
    if (lit && now - active > 60 * 1000000LL) lit = false;
    gpio_set_level(PIN_BL, lit);

    Input use = in;
    if (swallow) use.a = use.b = use.shake = false;
    Screen before = g.screen;
    int apples = apple_count(g);
    float heart = g.heart;
    update(g, use, dt);
    if (g.screen != before) beep(g.screen == Screen::Island ? 1800 : 900, 3);
    else if (apple_count(g) < apples) beep(1200, 2);
    else if (g.heart > heart) beep(2400, 2);
    if (beep_frames && !--beep_frames) {
      ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
      ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    }
    if (g.screen != before || now - saved > 60 * 1000000LL) {
      save(g);
      saved = now;
    }
    if (!lit) continue;
    render(g, use, fb);
    for (int i = 0; i < W * H; i++) fb[i] = __builtin_bswap16(fb[i]);
    esp_lcd_panel_draw_bitmap(panel, 0, 0, W, H, fb);
    xSemaphoreTake(sent, portMAX_DELAY);
  }
}
