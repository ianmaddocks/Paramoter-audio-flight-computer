#pragma once
#include <stddef.h>
#include <stdint.h>

#include "nav/Nav.h"

struct GpsData;
class Wind;
class NimBLECharacteristic;
class NimBLEServer;

// BLE telemetry on the Nordic UART service, in the format proven with FlyGaggle:
// pseudo-GPS $GPGGA/$GPRMC (barometric altitude), $LK8EX1 and $LXWP0. Without a GPS only the
// two vario sentences are sent. Up to two clients; the vario stays discoverable whenever there
// is room for another.
//
// A second, separate service feeds the pilot's watch (WatchPacket.h) and takes its vario
// on/off requests; the UART feed above is not affected by it.
class BleFeed {
 public:
  void begin();
  void update(const NavState& nav, const GpsData& gps, int batteryPct, bool recording);
  int clients() const;
  void sendWatch(const NavState& nav, const Wind& wind, int batteryPct, int varioMode);
  int takeVarioModeRequest();  // 0..2 as written by the watch, or -1
  uint32_t takeClockRequest();  // UTC seconds written by the watch, or 0
  int takeVolumeSteps();       // volume steps asked for by the watch since last time (+ louder)
  void sendVolume(int pct);    // tells the watch the vario volume

 private:
  void sendGps(const NavState& nav, const GpsData& gps);
  void sendVario(const NavState& nav, int batteryPct, bool recording);
  void sendBytes(const char* data, size_t len);
  void beginWatchService();

  NimBLEServer* server_ = nullptr;
  NimBLECharacteristic* tx_ = nullptr;
  NimBLECharacteristic* watchData_ = nullptr;
  NimBLECharacteristic* watchVolume_ = nullptr;
  uint32_t lastWatchMs_ = 0;
  uint8_t watchSeq_ = 0;
  uint32_t lastGpsMs_ = 0;
  uint32_t lastVarioMs_ = 0;
  uint32_t lastAvgMs_ = 0;
  uint32_t lastAdvCheckMs_ = 0;
  float vario30s_ = 0;
};
