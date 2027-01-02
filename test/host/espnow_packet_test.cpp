// PC test of the ESP-NOW telemetry frame (src/comms/EspNowPacket.h), the layout the vario and the receiver share.
#include <assert.h>
#include <math.h>
#include <stdio.h>

#include "EspNowPacket.h"

using namespace espnowpacket;

static bool close(double a, double b, double tol) { return fabs(a - b) <= tol; }

int main() {
  // CRC-16/CCITT-FALSE check value
  assert(crc16((const uint8_t*)"123456789", 9) == 0x29B1);

  Telemetry t;
  t.seq = 200;
  t.gpsFix = t.baroOk = t.flying = t.speedOk = true;
  t.batteryPct = 87;
  t.lat = 51.5074123;
  t.lon = -0.1277583;
  t.mslM = 432.1;
  t.aglM = -3.4f;
  t.varioMs = -2.75f;
  t.speedMs = 11.23f;
  t.trackDeg = 271.4f;
  t.sats = 9;
  uint8_t p[kSize];
  encode(t, p);
  assert(valid(p, kSize));
  assert(p[0] == kVersion && p[1] == 200 && p[2] == 15 && p[25] == 0);

  const Telemetry d = decode(p);
  assert(d.seq == 200 && d.gpsFix && d.baroOk && d.flying && d.speedOk && d.batteryPct == 87 && d.sats == 9);
  assert(close(d.lat, t.lat, 1e-7) && close(d.lon, t.lon, 1e-7) && close(d.mslM, 432.1, 0.05));
  assert(close(d.aglM, -3.4, 0.05) && close(d.varioMs, -2.75, 0.005) && close(d.speedMs, 11.23, 0.005));
  assert(d.trackDeg == 271);

  // damaged, short, long and other-version frames are refused
  for (size_t i = 0; i < kSize; ++i) {
    p[i] ^= 0x10;
    assert(!valid(p, kSize));
    p[i] ^= 0x10;
  }
  assert(!valid(p, kSize - 1) && !valid(p, kSize + 1));
  p[0] = kVersion + 1;
  seal(p);
  assert(!valid(p, kSize));

  // out-of-range and missing values
  Telemetry x;
  x.batteryPct = 250;
  x.lat = 51.0;  // no fix: no position is sent
  x.aglM = 1e9f;
  x.varioMs = NAN;
  x.speedMs = -1.0f;
  x.trackDeg = 359.6f;
  encode(x, p);
  Telemetry y = decode(p);
  assert(y.batteryPct == 100 && y.lat == 0 && y.varioMs == 0 && y.speedMs == 0 && y.trackDeg == 0);
  assert(close(y.aglM, 3276.7, 0.05));
  x.speedMs = NAN;
  x.trackDeg = -1.0f;
  encode(x, p);
  y = decode(p);
  assert(y.speedMs == 0 && y.trackDeg == 0);

  // loss counting, across the sequence wrap
  LossCounter c;
  c.add(250);
  assert(c.lost == 0);  // the first frame is not a gap
  c.add(251);
  c.add(251);  // repeated
  assert(c.lost == 0);
  c.add(2);  // 252..255, 0, 1 missed
  assert(c.lost == 6);

  puts("espnow_packet_test: ok");
  return 0;
}
