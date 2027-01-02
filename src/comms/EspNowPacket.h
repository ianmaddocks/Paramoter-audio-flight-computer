#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

// Fixed 28-byte ESP-NOW telemetry frame. Integers are little-endian (ESP32 native).
// 0 version, 1 sequence, 2 flags, 3 battery %, 4 latitude e7, 8 longitude e7,
// 12 MSL altitude dm, 16 AGL dm, 18 vertical speed cm/s, 20 ground speed cm/s,
// 22 track degrees, 24 satellites, 25 reserved, 26 CRC-16/CCITT over bytes 0..25.
namespace espnowpacket {
constexpr uint8_t kVersion = 1;
constexpr size_t kSize = 28;
enum Flag : uint8_t { GpsFix = 1, BaroOk = 2, Flying = 4, SpeedOk = 8 };

inline uint16_t crc16(const uint8_t* p, size_t n) {
  uint16_t crc = 0xFFFF;
  while (n--) {
    crc ^= (uint16_t)*p++ << 8;
    for (uint8_t i = 0; i < 8; ++i) crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
  }
  return crc;
}
inline void put16(uint8_t* p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
inline void put32(uint8_t* p, uint32_t v) {
  p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}
inline uint16_t get16(const uint8_t* p) { return (uint16_t)p[0] | (uint16_t)p[1] << 8; }
inline uint32_t get32(const uint8_t* p) {
  return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
inline int16_t signed16(float v, float scale) {
  if (!isfinite(v)) return 0;
  const long n = lroundf(v * scale);
  return (int16_t)(n < -32768 ? -32768 : n > 32767 ? 32767 : n);
}
inline int32_t signed32(double v, double scale) {
  if (!isfinite(v)) return 0;
  const double n = v * scale;
  return (int32_t)(n < -2147483647.0 ? -2147483647L : n > 2147483647.0 ? 2147483647L : llround(n));
}
inline void seal(uint8_t p[kSize]) { put16(p + 26, crc16(p, 26)); }
inline bool valid(const uint8_t* p, size_t n) {
  return n == kSize && p[0] == kVersion && get16(p + 26) == crc16(p, 26);
}
}  // namespace espnowpacket
