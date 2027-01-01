# Cardputer ADV and StickS3

Status: both build. **Neither has run on a device.** The M5StickC Plus2 is
still the only tested board.

## How it is put together

| | |
|---|---|
| Board choice | The ESP-IDF target: `esp32` is the Plus2, `esp32s3` is both new boards |
| One S3 firmware | `main/board_m5.cpp` asks M5Unified which of the two it is on |
| Plus2 | `main/board.cpp`, unchanged, no M5Unified |
| Settings | `sdkconfig.defaults` plus `sdkconfig.defaults.esp32s3` |
| Keyboard | `core/cardputer.cpp` turns keys into the buttons and tilts, tested |

## Controls

| Stick | Cardputer ADV | StickS3 |
|---|---|---|
| A | Enter | front button |
| B | Tab or `.` | side button |
| C | backtick or Backspace | power button, one click |
| A+B | Space | both buttons |
| Tilt left, right | `,` `/` or `a` `d` | tilt the stick |

## Differences from the Plus2

- No PSRAM: a photo is written to flash at once, so the shutter pauses briefly.
- No clock chip: he does not age while the device is switched fully off.
- About 157 KB of internal RAM free at build time, with the Wi-Fi speed
  options in internal RAM turned off to get there.

## To check on a real device

- [ ] Screen colours and rotation
- [ ] Every key and button, and waking from sleep with them
- [ ] Sound out, then the microphone after a sound
- [ ] Face down and tilt directions (Cardputer ADV IMU is not verified)
- [ ] Free memory with Wi-Fi and Bluetooth both on
- [ ] A photo, then the album
- [ ] Battery reading, IR, Grove sensors

## Not built

Four-way WASD, one-key shortcuts, typing to him, the typing game, Space to
talk, PCM mixing, Pet Radio, MicroSD, stick-to-stick by ESP-NOW.
