// Host test for the watch packet (src/comms/WatchPacket.h). Not part of the firmware build.
//   c++ -std=c++17 -I src/comms test/host/watch_packet_test.cpp -o /tmp/watch_packet_test && /tmp/watch_packet_test
// The golden bytes are the same as in the ParaWatch app's Tests/main.swift.
#include <cstddef>
#include <cstdio>

#include "WatchPacket.h"

static int failures = 0;
#define CHECK(cond)                              \
  do {                                           \
    if (!(cond)) {                               \
      ++failures;                                \
      printf("FAIL line %d: %s\n", __LINE__, #cond); \
    }                                            \
  } while (0)

int main() {
  using namespace watchpacket;
  Data d;
  d.flags = BaroOk | AglOk | Flying | WindOk | SpeedOk;
  d.seq = 7;
  d.batteryPct = 85;
  d.varioMode = 2;
  d.aglM = -2.5f;
  d.varioMs = 1.25f;
  d.flightTimeS = 600;
  d.windFromDeg = 270;
  d.windMs = 5.5f;
  d.speedMs = 12.34f;
  d.trackDeg = 90;
  uint8_t out[kSize];
  pack(d, out);
  const uint8_t golden[kSize] = {0x01, 0x1f, 0x07, 0x55, 0xe7, 0xff, 0x7d, 0x00, 0x58, 0x02,
                                 0x0e, 0x01, 0x26, 0x02, 0xd2, 0x04, 0x5a, 0x00, 0x02, 0x00};
  CHECK(memcmp(out, golden, kSize) == 0);

  // GPS state: fitted and no fix is what a watch shows as "GPS not locked"; the bits are 64 and 128.
  d.flags = BaroOk;
  pack(d, out);
  CHECK((out[1] & (GpsFitted | GpsFix)) == 0);
  d.flags = BaroOk | GpsFitted;
  pack(d, out);
  CHECK(out[1] == 0x41);
  d.flags = BaroOk | GpsFitted | GpsFix;
  pack(d, out);
  CHECK(out[1] == 0xc1);
  d.flags = BaroOk | AglOk | Flying | WindOk | SpeedOk;

  // The landing zone bearing is only sent with its flag, in 2 degree steps.
  d.lzBearingDeg = 200;
  pack(d, out);
  CHECK(out[19] == 0);
  d.flags |= LzOk;
  pack(d, out);
  CHECK(out[19] == 100);
  d.lzBearingDeg = 359.5f;
  pack(d, out);
  CHECK(out[19] == 0);  // wraps to north

  // Out of range and not-a-number values are clamped, never wrapped.
  d.aglM = 1e9f;
  d.varioMs = NAN;
  d.flightTimeS = 1000000;
  d.speedMs = -3;
  pack(d, out);
  CHECK(out[4] == 0xff && out[5] == 0x7f);    // 32767
  CHECK(out[6] == 0x00 && out[7] == 0x80);    // NaN goes to the lowest value: never read as a climb
  CHECK(out[8] == 0xff && out[9] == 0xff);    // 65535
  CHECK(out[14] == 0x00 && out[15] == 0x00);  // 0

  printf(failures ? "%d FAILED\n" : "ALL PASSED\n", failures);
  return failures ? 1 : 0;
}
