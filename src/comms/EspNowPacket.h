#pragma once
#include <math.h>
#include <stddef.h>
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

// The frame's contents in SI units.
struct Telemetry {
  uint8_t seq = 0;
  bool gpsFix = false, baroOk = false, flying = false, speedOk = false;
  int batteryPct = 0;
  double lat = 0, lon = 0, mslM = 0;
  float aglM = 0, varioMs = 0, speedMs = 0, trackDeg = 0;
  uint8_t sats = 0;
};

inline void encode(const Telemetry& t, uint8_t p[kSize]) {
  memset(p, 0, kSize);
  p[0] = kVersion;
  p[1] = t.seq;
  p[2] = (uint8_t)((t.gpsFix ? GpsFix : 0) | (t.baroOk ? BaroOk : 0) | (t.flying ? Flying : 0) | (t.speedOk ? SpeedOk : 0));
  p[3] = (uint8_t)(t.batteryPct < 0 ? 0 : t.batteryPct > 100 ? 100 : t.batteryPct);
  put32(p + 4, (uint32_t)signed32(t.gpsFix ? t.lat : 0.0, 1e7));  // no position without a fix
  put32(p + 8, (uint32_t)signed32(t.gpsFix ? t.lon : 0.0, 1e7));
  put32(p + 12, (uint32_t)signed32(t.mslM, 10.0));
  put16(p + 16, (uint16_t)signed16(t.aglM, 10.0f));
  put16(p + 18, (uint16_t)signed16(t.varioMs, 100.0f));
  const long speedCm = t.speedMs > 0 ? lroundf(t.speedMs * 100.0f) : 0;  // (false for NaN too)
  put16(p + 20, (uint16_t)(speedCm > 65535 ? 65535 : speedCm));
  const long track = t.trackDeg >= 0 ? lroundf(t.trackDeg) % 360 : 0;  // 359.6 is north, not 359
  put16(p + 22, (uint16_t)track);
  p[24] = t.sats;
  seal(p);
}

// The caller checks the frame with valid() first.
inline Telemetry decode(const uint8_t p[kSize]) {
  Telemetry t;
  t.seq = p[1];
  t.gpsFix = p[2] & GpsFix;
  t.baroOk = p[2] & BaroOk;
  t.flying = p[2] & Flying;
  t.speedOk = p[2] & SpeedOk;
  t.batteryPct = p[3];
  t.lat = (int32_t)get32(p + 4) / 1e7;
  t.lon = (int32_t)get32(p + 8) / 1e7;
  t.mslM = (int32_t)get32(p + 12) / 10.0;
  t.aglM = (int16_t)get16(p + 16) / 10.0f;
  t.varioMs = (int16_t)get16(p + 18) / 100.0f;
  t.speedMs = get16(p + 20) / 100.0f;
  t.trackDeg = get16(p + 22);
  t.sats = p[24];
  return t;
}

// Frames missed, from the gaps in the sequence numbers. Must see every received frame. A repeated
// number is not a loss; a gap of 256 frames or more (51 s at 5 Hz) is under-counted.
struct LossCounter {
  uint32_t lost = 0;
  uint8_t last = 0;
  bool have = false;
  void add(uint8_t seq) {
    if (have && seq != last) lost += (uint8_t)(seq - last - 1);
    last = seq;
    have = true;
  }
};
}  // namespace espnowpacket
