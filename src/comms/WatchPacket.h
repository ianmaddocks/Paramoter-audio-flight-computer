#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

// The 20-byte, little-endian packet sent to the pilot's watch (ParaWatch app, Sources/WatchPacket.swift;
// keep the two in step). One notification at the default MTU, so it is never split.
//   0 version  1 flags (see Flag below)  2 sequence  3 battery %
//   4 AGL dm (int16)       6 climb cm/s (int16)    8 flight time s     10 wind from, degrees
//  12 wind speed cm/s     14 ground speed cm/s    16 track, degrees    18 vario mode (0 off, 1 auto, 2 on)
//  19 bearing to the landing zone, degrees / 2 (only with the LzOk flag, otherwise 0)
namespace watchpacket {

constexpr uint8_t kVersion = 1;
constexpr size_t kSize = 20;
// GpsFitted: a GPS module is present. GpsFix: it has a position fix. A watch shows "GPS not locked" when GpsFitted is set and GpsFix is not
// (both clear: a Basic vario, nothing to show). Older watch apps ignore the two bits.
enum Flag : uint8_t { BaroOk = 1, AglOk = 2, Flying = 4, WindOk = 8, SpeedOk = 16, LzOk = 32, GpsFitted = 64, GpsFix = 128 };

struct Data {
  uint8_t flags = 0, seq = 0, batteryPct = 0, varioMode = 1;
  float aglM = 0, varioMs = 0, windFromDeg = 0, windMs = 0, speedMs = 0, trackDeg = 0, lzBearingDeg = 0;
  uint32_t flightTimeS = 0;
};

inline void put16(uint8_t* p, float v, float lo, float hi) {
  if (!(v > lo)) v = lo;  // also catches NaN
  if (v > hi) v = hi;
  const uint16_t u = (uint16_t)(int32_t)lroundf(v);
  p[0] = u & 0xFF;
  p[1] = u >> 8;
}

inline void pack(const Data& d, uint8_t out[kSize]) {
  memset(out, 0, kSize);
  out[0] = kVersion;
  out[1] = d.flags;
  out[2] = d.seq;
  out[3] = d.batteryPct;
  put16(out + 4, d.aglM * 10.0f, -32768, 32767);
  put16(out + 6, d.varioMs * 100.0f, -32768, 32767);
  put16(out + 8, (float)d.flightTimeS, 0, 65535);
  put16(out + 10, d.windFromDeg, 0, 360);
  put16(out + 12, d.windMs * 100.0f, 0, 65535);
  put16(out + 14, d.speedMs * 100.0f, 0, 65535);
  put16(out + 16, d.trackDeg, 0, 360);
  out[18] = d.varioMode;
  if (d.flags & LzOk) out[19] = (uint8_t)(lroundf(d.lzBearingDeg / 2.0f) % 180);
}

}  // namespace watchpacket
