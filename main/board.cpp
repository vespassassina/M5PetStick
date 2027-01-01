#include "board.h"
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "clock.h"
#include "driver/i2c_master.h"
#include "driver/i2s_pdm.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "driver/uart.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_rom_sys.h"
#include "esp_sleep.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "game.h"

#if CONFIG_IDF_TARGET_ESP32S3
// M5Stack Cardputer-Adv (K132-ADV) pins
#define PIN_HOLD GPIO_NUM_46
#define PIN_BUZZ GPIO_NUM_42
#define PIN_IR GPIO_NUM_44
#define PIN_BL GPIO_NUM_38
#define PIN_LCD_MOSI 35
#define PIN_LCD_SCLK 36
#define PIN_LCD_CS GPIO_NUM_37
#define PIN_LCD_DC GPIO_NUM_34
#define PIN_LCD_RST GPIO_NUM_33
#define PIN_I2C_SDA GPIO_NUM_8
#define PIN_I2C_SCL GPIO_NUM_9
#define PIN_GROVE_SDA GPIO_NUM_2
#define PIN_GROVE_SCL GPIO_NUM_1
#define PIN_MIC_CLK GPIO_NUM_43
#define PIN_MIC_DATA GPIO_NUM_46
#else
// M5StickC Plus2 pins
#define PIN_HOLD GPIO_NUM_4  // keeps the power on
#define PIN_BUZZ GPIO_NUM_2
#define PIN_IR GPIO_NUM_19
#define PIN_BL GPIO_NUM_27
#define PIN_LCD_MOSI 15
#define PIN_LCD_SCLK 13
#define PIN_LCD_CS GPIO_NUM_5
#define PIN_LCD_DC GPIO_NUM_14
#define PIN_LCD_RST GPIO_NUM_12
#define PIN_I2C_SDA GPIO_NUM_21
#define PIN_I2C_SCL GPIO_NUM_22
#define PIN_GROVE_SDA GPIO_NUM_32
#define PIN_GROVE_SCL GPIO_NUM_33
#define PIN_MIC_CLK GPIO_NUM_0
#define PIN_MIC_DATA GPIO_NUM_34
#endif

static SemaphoreHandle_t sent;
static esp_lcd_panel_handle_t panel;
static i2c_master_dev_handle_t imu, rtc;
static i2c_master_bus_handle_t grove_bus = nullptr;
static i2c_master_dev_handle_t grove_sht = nullptr, grove_nfc = nullptr;
static adc_oneshot_unit_handle_t adc;
static adc_cali_handle_t cali;
static i2s_chan_handle_t mic_rx = nullptr;

static void mic_init() {
  // M5StickC Plus2 SPM1423 PDM microphone: CLK = GPIO0, DATA = GPIO34
  i2s_chan_config_t ch = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  ch.dma_desc_num = 8;  // a quarter of a second: nothing is lost between two pictures
  ch.dma_frame_num = 512;
  if (i2s_new_channel(&ch, nullptr, &mic_rx) != ESP_OK) { mic_rx = nullptr; return; }
  i2s_pdm_rx_config_t cfg = {
      .clk_cfg = I2S_PDM_RX_CLK_DEFAULT_CONFIG(16000),
      .slot_cfg = I2S_PDM_RX_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
      .gpio_cfg = {.clk = PIN_MIC_CLK, .din = PIN_MIC_DATA, .invert_flags = {.clk_inv = false}},
  };
  if (i2s_channel_init_pdm_rx_mode(mic_rx, &cfg) != ESP_OK || i2s_channel_enable(mic_rx) != ESP_OK) {
    i2s_del_channel(mic_rx);
    mic_rx = nullptr;
  }
}

int mic_read(int16_t *buf, int max_samples) {
  if (!mic_rx || !buf || max_samples <= 0) return 0;
  size_t got = 0;
  const esp_err_t e = i2s_channel_read(mic_rx, buf, size_t(max_samples) * sizeof(int16_t), &got, 5);
  if (e != ESP_OK && e != ESP_ERR_TIMEOUT) return 0;  // on time out: what there was
  return int(got / sizeof(int16_t));
}

static bool on_sent(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t *, void *) {
  BaseType_t woken = pdFALSE;
  xSemaphoreGiveFromISR(sent, &woken);
  return woken == pdTRUE;
}
static void screen_init() {
  sent = xSemaphoreCreateBinary();
  spi_bus_config_t bus = {};
  bus.mosi_io_num = PIN_LCD_MOSI;
  bus.sclk_io_num = PIN_LCD_SCLK;
  bus.miso_io_num = bus.quadwp_io_num = bus.quadhd_io_num = -1;
  bus.max_transfer_sz = W * H * 2;
  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
  esp_lcd_panel_io_spi_config_t io_cfg = {};
  io_cfg.cs_gpio_num = PIN_LCD_CS;
  io_cfg.dc_gpio_num = PIN_LCD_DC;
  io_cfg.pclk_hz = 40 * 1000 * 1000;
  io_cfg.lcd_cmd_bits = io_cfg.lcd_param_bits = 8;
  io_cfg.trans_queue_depth = 4;
  io_cfg.on_color_trans_done = on_sent;
  esp_lcd_panel_io_handle_t io;
  ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &io_cfg, &io));
  esp_lcd_panel_dev_config_t cfg = {};
  cfg.reset_gpio_num = PIN_LCD_RST;
  cfg.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
  cfg.bits_per_pixel = 16;
  ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io, &cfg, &panel));
  esp_lcd_panel_reset(panel);
  esp_lcd_panel_init(panel);
  esp_lcd_panel_invert_color(panel, true);
  esp_lcd_panel_swap_xy(panel, true);  // landscape, USB on the right
  esp_lcd_panel_mirror(panel, true, false);
  esp_lcd_panel_set_gap(panel, 40, 53);
  esp_lcd_panel_disp_on_off(panel, true);
}
void screen_show(uint16_t *fb) {
  for (int i = 0; i < W * H; i++) fb[i] = __builtin_bswap16(fb[i]);
  if (esp_lcd_panel_draw_bitmap(panel, 0, 0, W, H, fb) == ESP_OK) xSemaphoreTake(sent, portMAX_DELAY);
}
void screen_light(int level) {
  static const int duty[] = {0, 260, 520, 1024};
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1, duty[level]);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1);
}
void screen_power(bool on) {
  if (!on) {
    screen_light(0);
    ledc_stop(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1, 0);
    esp_lcd_panel_disp_on_off(panel, false);
    esp_lcd_panel_disp_sleep(panel, true);
  } else {
    esp_lcd_panel_disp_sleep(panel, false);
    esp_lcd_panel_disp_on_off(panel, true);
  }
}

static bool wr(i2c_master_dev_handle_t d, uint8_t reg, uint8_t v) {
  const uint8_t b[2] = {reg, v};
  return i2c_master_transmit(d, b, 2, 100) == ESP_OK;
}
static bool rd(i2c_master_dev_handle_t d, uint8_t reg, uint8_t *out, size_t n) {
  return i2c_master_transmit_receive(d, &reg, 1, out, n, 100) == ESP_OK;
}
static void i2c_init() {
  i2c_master_bus_config_t bus = {};
  bus.i2c_port = I2C_NUM_0;
  bus.sda_io_num = PIN_I2C_SDA;
  bus.scl_io_num = PIN_I2C_SCL;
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
  wr(imu, 0x6B, 0x01);  // wake
  wr(imu, 0x1C, 0x10);  // +-8 g
  wr(imu, 0x6C, 0x07);  // the gyroscope is not used
}
bool motion(float g[3]) {
  uint8_t r[6];
  if (!rd(imu, 0x3B, r, 6)) return false;
  for (int i = 0; i < 3; i++) g[i] = (int16_t)(r[i * 2] << 8 | r[i * 2 + 1]) / 4096.f;
  return true;
}

static int bcd(uint8_t v) { return (v >> 4) * 10 + (v & 15); }
static uint8_t to_bcd(int v) { return (v / 10) << 4 | v % 10; }
void rtc_set(int64_t winter) {
  const Clock c = from_seconds(winter);
  const uint8_t w[8] = {0x02, to_bcd(int(winter % 60)), to_bcd(c.mi), to_bcd(c.h), to_bcd(c.d), 0, to_bcd(c.mo), to_bcd(c.y % 100)};
  i2c_master_transmit(rtc, w, sizeof w, 100);
}
int64_t rtc_read() {
  uint8_t r[7];
  if (!rd(rtc, 0x02, r, 7)) return 0;
  Clock c;
  const int s = bcd(r[0] & 0x7f);
  c.mi = bcd(r[1] & 0x7f);
  c.h = bcd(r[2] & 0x3f);
  c.d = bcd(r[3] & 0x3f);
  c.mo = bcd(r[5] & 0x1f);
  c.y = 2000 + bcd(r[6]);
  if (!(r[0] & 0x80) && s < 60 && c.mi < 60 && c.h < 24 && c.y >= 2026 && c.mo >= 1 && c.mo <= 12 && c.d >= 1 && c.d <= days_in(c.y, c.mo))
    return seconds(c) + s;
  // It lost power: start from the build time, better than nothing.
  static const char names[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
  char mon[4] = "";
  sscanf(__DATE__, "%3s %d %d", mon, &c.d, &c.y);
  sscanf(__TIME__, "%d:%d", &c.h, &c.mi);
  c.mo = int(strstr(names, mon) - names) / 3 + 1;
  rtc_set(from_local(c));
  return from_local(c);
}

static void battery_init() {
  adc_oneshot_unit_init_cfg_t u = {};
  u.unit_id = ADC_UNIT_1;
  adc_oneshot_chan_cfg_t c = {};
  c.atten = ADC_ATTEN_DB_12;
  c.bitwidth = ADC_BITWIDTH_12;
#if ADC_CALI_SCHEME_CURVE_FITTING_SUPPORTED
  adc_cali_curve_fitting_config_t k = {};
  k.unit_id = ADC_UNIT_1;
  k.atten = c.atten;
  k.bitwidth = c.bitwidth;
  if (adc_oneshot_new_unit(&u, &adc) != ESP_OK || adc_oneshot_config_channel(adc, ADC_CHANNEL_2, &c) != ESP_OK ||
      adc_cali_create_scheme_curve_fitting(&k, &cali) != ESP_OK) cali = nullptr;
#else
  adc_cali_line_fitting_config_t k = {};
  k.unit_id = ADC_UNIT_1;
  k.atten = c.atten;
  k.bitwidth = c.bitwidth;
  if (adc_oneshot_new_unit(&u, &adc) != ESP_OK || adc_oneshot_config_channel(adc, ADC_CHANNEL_2, &c) != ESP_OK ||
      adc_cali_create_scheme_line_fitting(&k, &cali) != ESP_OK) cali = nullptr;
#endif
}
int battery_mv() {
  int sum = 0;
  for (int i = 0, mv; i < 16; i++) {
    if (!cali || adc_oneshot_get_calibrated_result(adc, cali, ADC_CHANNEL_2, &mv) != ESP_OK) return 0;
    sum += mv;
  }
  return sum / 16 * 2;  // the board halves it
}

static void pwm(ledc_timer_t timer, ledc_channel_t channel, int pin, int hz) {
  ledc_timer_config_t t = {};
  t.speed_mode = LEDC_LOW_SPEED_MODE;
  t.duty_resolution = LEDC_TIMER_10_BIT;
  t.timer_num = timer;
  t.freq_hz = hz;
  t.clk_cfg = LEDC_AUTO_CLK;
  ESP_ERROR_CHECK(ledc_timer_config(&t));
  ledc_channel_config_t c = {};
  c.gpio_num = pin;
  c.speed_mode = LEDC_LOW_SPEED_MODE;
  c.channel = channel;
  c.timer_sel = timer;
  ESP_ERROR_CHECK(ledc_channel_config(&c));
}
void tone_on(int hz) {
  ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, hz);
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 128);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}
void tone_off() { ledc_stop(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0); }

static void ir_mark(int us) {
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2, 85);  // ~33% duty at 38 kHz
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

static void grove_init() {
  i2c_master_bus_config_t bus = {};
  bus.i2c_port = I2C_NUM_1;
  bus.sda_io_num = PIN_GROVE_SDA;
  bus.scl_io_num = PIN_GROVE_SCL;
  bus.clk_source = I2C_CLK_SRC_DEFAULT;
  bus.flags.enable_internal_pullup = true;
  if (i2c_new_master_bus(&bus, &grove_bus) != ESP_OK) { grove_bus = nullptr; return; }
  i2c_device_config_t dev = {};
  dev.scl_speed_hz = 100000;
  if (i2c_master_probe(grove_bus, 0x44, 20) == ESP_OK) {  // SHT30 / SHT40 (ENV III / IV)
    dev.device_address = 0x44;
    i2c_master_bus_add_device(grove_bus, &dev, &grove_sht);
  }
  if (i2c_master_probe(grove_bus, 0x28, 20) == ESP_OK) {  // MFRC522 / WS1850S (M5Stack RFID2)
    dev.device_address = 0x28;
    i2c_master_bus_add_device(grove_bus, &dev, &grove_nfc);
  }
}

bool grove_env_read(float &temp_c, float &hum_pct, float &hpa) {
  if (!grove_sht) return false;
  const uint8_t cmd[2] = {0x2C, 0x06};  // SHT30 single-shot high repeatability
  uint8_t r[6] = {};
  if (i2c_master_transmit(grove_sht, cmd, 2, 30) != ESP_OK) return false;
  esp_rom_delay_us(15000);
  if (i2c_master_receive(grove_sht, r, 6, 30) != ESP_OK) return false;
  const uint16_t rt = (uint16_t(r[0]) << 8) | r[1];
  const uint16_t rh = (uint16_t(r[3]) << 8) | r[4];
  temp_c = -45.f + 175.f * float(rt) / 65535.f;
  hum_pct = 100.f * float(rh) / 65535.f;
  hpa = 1013.f;
  return true;
}

int grove_nfc_poll(uint8_t uid[10]) {
  if (!grove_nfc || !uid) return 0;
  // Lightweight MFRC522 FIFO level check (0 if no card present)
  const uint8_t reg = 0x0A;
  uint8_t lvl = 0;
  if (i2c_master_transmit_receive(grove_nfc, &reg, 1, &lvl, 1, 10) != ESP_OK) return 0;
  lvl &= 0x7F;
  if (lvl < 4 || lvl > 10) return 0;
  const uint8_t fifo = 0x09;
  if (i2c_master_transmit_receive(grove_nfc, &fifo, 1, uid, lvl, 10) != ESP_OK) return 0;
  return int(lvl);
}

bool pressed(gpio_num_t pin) {
  if (gpio_get_level(pin)) return false;
  esp_rom_delay_us(200);  // B's pin dips by itself now and then
  return !gpio_get_level(pin);
}

void light_sleep(int ms) {
  for (auto p : {PIN_A, PIN_B, PIN_C}) {
    if (pressed(p)) gpio_wakeup_disable(p);  // else it would not sleep at all
    else gpio_wakeup_enable(p, GPIO_INTR_LOW_LEVEL);
  }
  esp_sleep_enable_gpio_wakeup();
  esp_sleep_enable_timer_wakeup(ms * 1000LL);
  uart_wait_tx_idle_polling((uart_port_t)CONFIG_ESP_CONSOLE_UART_NUM);
  esp_light_sleep_start();
}

bool usb_line() {
  int up = 0;
  for (int i = 0; i < 8; i++) up += gpio_get_level(GPIO_NUM_3);  // more than one bit of whatever a computer sends
  return up > 0;
}

void board_init() {
  gpio_set_pull_mode(GPIO_NUM_3, GPIO_PULLDOWN_ONLY);
  gpio_set_direction(PIN_HOLD, GPIO_MODE_OUTPUT);
  gpio_set_level(PIN_HOLD, 1);
  gpio_hold_en(PIN_HOLD);  // also while asleep
  for (auto p : {PIN_A, PIN_B, PIN_C}) gpio_set_direction(p, GPIO_MODE_INPUT);  // the board has pull-ups
  screen_init();
  i2c_init();
  grove_init();
  battery_init();
  mic_init();
  pwm(LEDC_TIMER_0, LEDC_CHANNEL_0, PIN_BUZZ, 1000);
  pwm(LEDC_TIMER_1, LEDC_CHANNEL_1, PIN_BL, 1000);
  pwm(LEDC_TIMER_2, LEDC_CHANNEL_2, PIN_IR, 38000);
}
