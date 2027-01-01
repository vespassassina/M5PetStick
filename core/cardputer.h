#pragma once
#include <cstddef>
#include <cstdint>
#include "game.h"
#include "save.h"

// Sprint 33.2: Cardputer-Adv 56-key keyboard shortcuts, direct chat, and typing mini-game
bool map_key_shortcut(char key, Input &in);

struct PetChat {
  char buf[48] = {};
  int len = 0;
};
void chat_type(PetChat &c, char ch);
bool chat_submit(Game &g, PetChat &c, char *reply, size_t reply_cap);

struct TypingGame {
  bool active = false;
  bool won = false;
  char target[16] = {};
  int pos = 0;
  int mistakes = 0;
};
void typing_start(TypingGame &t, uint32_t seed);
void typing_key(Game &g, TypingGame &t, char ch);

// Sprint 33.3: ES8311 16-bit PCM formant Animalese synthesizer
void pcm_render_animalese(const char *text, int species, int stage, uint32_t own, int sample_rate, int16_t *out, int count, float start_t);

// Sprint 33.4: MicroSD mod-pack parser (hostile-input capped <= 2048 bytes)
struct ModPack {
  char title[24] = {};
  uint16_t accent_rgb565 = 0;
  uint8_t bonus_shells = 0;
  bool valid = false;
};
bool parse_mod_pack(const char *json, size_t len, ModPack &out);

// Sprint 33.5: Atomic CRC-32 chunked ESP-NOW Pet Transfer (Cardputer-Adv <-> Plus2 Pokéwalker)
constexpr int TRANSFER_CHUNK_BYTES = 64;
constexpr int TRANSFER_MAX_CHUNKS = (SAVE_SIZE + TRANSFER_CHUNK_BYTES - 1) / TRANSFER_CHUNK_BYTES;

struct TransferTx {
  uint8_t data[SAVE_SIZE] = {};
  size_t len = 0;
  uint32_t token = 0;
  uint32_t crc32 = 0;
  int total = 0;
};

struct TransferRx {
  uint8_t data[SAVE_SIZE] = {};
  uint32_t seen_mask = 0;
  uint32_t token = 0;
  uint32_t expected_crc = 0;
  int total = 0;
  size_t total_len = 0;
};

void transfer_tx_init(TransferTx &tx, const uint8_t *save, size_t len, uint32_t token);
size_t transfer_tx_chunk(const TransferTx &tx, int idx, uint8_t out[80]);
void transfer_rx_init(TransferRx &rx);
bool transfer_rx_chunk(TransferRx &rx, const uint8_t *pkt, size_t len);
bool transfer_rx_finish(const TransferRx &rx, uint8_t *out_save, size_t cap, uint32_t &ack_token);

// The real keyboard (TCA8418): which keys are down, and what they press.
struct Keys { uint64_t down = 0; };  // one bit a key: y * 14 + x, as printed on it
enum : uint8_t { KEY_A = 1, KEY_B = 2, KEY_C = 4, KEY_LEFT = 8, KEY_RIGHT = 16 };
void key_event(Keys &k, uint8_t raw);
uint8_t key_buttons(const Keys &k);
