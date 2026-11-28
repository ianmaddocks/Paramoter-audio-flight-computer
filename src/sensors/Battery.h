#pragma once
#include <stdint.h>

#include "sensors/BatteryLearn.h"

// ADC pin millivolts to battery volts through the divider and the calibration setting.
float batteryVoltsFromMv(float mv);
// One step of the smoothing of the reading (the first reading, prev = 0, is taken as it is).
float batteryFilter(float prev, float reading);

// The voltage the percentage and minutes left are worked out from. Off the charger it only comes down, so neither
// figure goes back up when the voltage recovers. Just after the charger comes off it comes down slowly (see step).
struct BatteryShown {
  float volts = 0;
  bool wasCharging = false;
  bool settling = false;
  // Call about once a second with the smoothed reading; fullV is the "voltage shown as 100%" setting.
  void step(float reading, bool charging, float fullV);
};

class Battery {
 public:
  void begin();
  void update(uint32_t nowMs);
  float volts() const { return volts_; }
  // The minutes left at this voltage as a share of those on a full battery: the same table as the minutes.
  int percent() const;
  // Estimated minutes of battery left, -1 when unknown (charging, or not on battery).
  int minutesLeftOrUnknown() const;
  bool learned() const { return learner_.learned(); }
  // On charge: the voltage is at or above the "shown as charging above" setting.
  bool charging() const;

 private:
  void updateShown();

  float volts_ = 0;
  BatteryShown shown_;
  uint32_t lastMs_ = 0;
  bool wasSim_ = false;
  float simV_ = 0;
  BatteryLearner learner_;
};
