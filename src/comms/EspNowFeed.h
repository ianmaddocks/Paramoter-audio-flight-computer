#pragma once
#include <stdint.h>
#include "nav/Nav.h"

// Long-range ESP-NOW broadcast telemetry. Uses the existing Wi-Fi AP radio/channel;
// does not create another network or interfere with the BLE service API.
class EspNowFeed {
 public:
  bool begin();
  void update(const NavState& nav, int batteryPct);
 private:
  uint32_t lastSendMs_ = 0;
  uint8_t sequence_ = 0;
  bool ready_ = false;
};
