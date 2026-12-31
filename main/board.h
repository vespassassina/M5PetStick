#pragma once
#include <cstdint>
#include "driver/gpio.h"
// Board pin mapping: M5StickC Plus2 (ESP32) vs Cardputer-Adv (ESP32-S3)
#if CONFIG_IDF_TARGET_ESP32S3
#define PIN_A GPIO_NUM_0
#define PIN_B GPIO_NUM_1
#define PIN_C GPIO_NUM_2
#else
#define PIN_A GPIO_NUM_37
#define PIN_B GPIO_NUM_39
#define PIN_C GPIO_NUM_35  // also the power button: held 6 s, the stick is off
#endif
void board_init();
bool pressed(gpio_num_t pin);
void screen_show(uint16_t *fb);     // swaps the bytes of fb in place
void screen_power(bool on);         // off also puts out the light
void screen_light(int level);       // 1..3
bool motion(float g[3]);
int64_t rtc_read();                 // Central European winter time, 0 = no answer
void rtc_set(int64_t winter);
bool usb_line();                    // the USB chip holds our RX line up; without USB it has no power
int battery_mv();                   // 0 = unknown
void tone_on(int hz);
void tone_off();
int mic_read(int16_t *buf, int max_samples);  // M5StickC Plus2 SPM1423 PDM mic (0 if unavailable)
void ir_send_nec(uint32_t frame);             // Sprint 32.1: GPIO19 38 kHz NEC IR emitter
bool grove_env_read(float &temp_c, float &hum_pct, float &hpa);  // Sprint 34: Grove I2C ENV III/IV (false if absent)
int grove_nfc_poll(uint8_t uid[10]);                             // Sprint 34: Grove I2C RFID/NFC UID len (0 if absent)
void light_sleep(int ms);           // or until a button goes down
