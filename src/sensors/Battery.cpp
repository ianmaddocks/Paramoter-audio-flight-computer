#include "Battery.h"

#include <Arduino.h>

#include "Pins.h"
#include "Settings.h"
#include "sensors/Mic.h"
#include "test/Sim.h"

// mic::begin() must run first: while its ADC DMA is running it owns ADC1 and samples the
// battery pin too; analogRead is only used if the DMA sampler failed to start.
void Battery::begin() {
  if (!mic::running()) analogSetPinAttenuation(pins::BATT_ADC, ADC_11db);
  lastMs_ = 0;
  learner_.begin();
}

void Battery::update(uint32_t nowMs) {
  if (lastMs_ && nowMs - lastMs_ < 1000) return;
  lastMs_ = nowMs;
  if (sim::battOn()) {  // test build only; the learner is not fed simulated voltages
    volts_ = sim::battV();
    if (!wasSim_ || volts_ != simV_) shown_ = BatteryShown();  // each new simulated voltage is taken as it is
    simV_ = volts_;
    wasSim_ = true;
    updateShown();
    return;
  }
  if (wasSim_) {  // back to the real battery: start from a fresh reading, not the simulated one
    wasSim_ = false;
    volts_ = 0;
  }
  float mv;
  if (mic::running()) {
    int32_t m = mic::batteryMilliVolts();
    if (m < 0) return;
    mv = (float)m;
  } else {
    uint32_t sum = 0;
    for (int i = 0; i < 16; ++i) sum += analogReadMilliVolts(pins::BATT_ADC);
    mv = sum / 16.0f;
  }
  volts_ = batteryFilter(volts_, batteryVoltsFromMv(mv));
  if (g_cfg.battLearn) learner_.update(volts_, nowMs);
  updateShown();
}

// Off the charger the voltage falls by up to 0.2 V within a minute and then settles: shown as it is, the percentage
// would drop by tens of percent at once. So after the charger comes off, the shown voltage starts at "full" and comes
// down no faster than 0.01 V a minute until it meets the real one. From then on it follows the real one down at once
// and never up, unless the voltage rises by more than a recovery can (a charger too weak to show as charging).
void BatteryShown::step(float reading, bool charging, float fullV) {
  constexpr float kSettlePerStep = 0.01f / 60.0f;  // volts a second
  constexpr float kRiseV = 0.06f;
  if (charging) {
    volts = reading;
    settling = false;
  } else {
    if (wasCharging) {
      settling = true;
      volts = fminf(volts, fullV);  // come down from 100%, not from the charger's voltage
    }
    if (reading <= volts) {
      volts = settling ? fmaxf(reading, volts - kSettlePerStep) : reading;
      if (volts <= reading) settling = false;
    } else if (!settling && reading > volts + kRiseV) {
      volts = reading;
    }
  }
  wasCharging = charging;
}

void Battery::updateShown() { shown_.step(volts_, charging(), g_cfg.battFullV); }

bool Battery::charging() const {
  // (Only the charger's voltage: the voltage also rises for a few minutes after the charger comes off, which the learner's
  // rising-voltage check takes for charging and which must not show as charging.)
  return volts_ >= 2.5f && volts_ >= g_cfg.battChargeV;
}

float batteryVoltsFromMv(float mv) { return mv / 1000.0f * g_cfg.battDivider * g_cfg.battCal; }

float batteryFilter(float prev, float v) { return prev == 0 ? v : prev + (v - prev) * 0.2f; }

int Battery::percent() const {
  const float full = learner_.minutesAt(g_cfg.battFullV);
  if (full <= 0) return 0;
  return (int)constrain(lroundf(100.0f * learner_.minutesAt(shown_.volts) / full), 0L, 100L);
}

int Battery::minutesLeftOrUnknown() const {
  if (!g_cfg.battLearn || charging()) return -1;
  return learner_.minutesLeft(shown_.volts);
}
