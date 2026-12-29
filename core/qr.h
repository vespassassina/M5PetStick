#pragma once
#include <cstdint>
constexpr int QR = 29;  // version 3, level L: up to 53 bytes
bool qr(const char *text, uint8_t out[QR * QR]);  // 1 = dark
