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

// The voltage the percentage and minutes left are worked out from. Off the charger the voltage falls by about 0.2 V
// within a minute and then settles: shown as it is, the percentage would drop by tens of percent at once. After the
// charger comes off, the shown voltage instead comes down no faster than kSettleVPerS until it meets the real one,
// and from then on it is the real one, so the end of a discharge is shown without delay.
void Battery::updateShown() {
  constexpr float kSettleVPerS = 0.01f / 60.0f;  // 0.01 V a minute: well over 10 minutes for the drop off the charger
  const bool chg = charging();
  if (chg) {
    shownV_ = volts_;
    settling_ = false;
  } else if (wasCharging_) {
    settling_ = true;
    shownV_ = fminf(shownV_, g_cfg.battFullV);  // come down from 100%, not from the charger's voltage
  }
  wasCharging_ = chg;
  if (!chg) {
    if (settling_ && volts_ < shownV_) shownV_ = fmaxf(volts_, shownV_ - kSettleVPerS);  // called once a second
    else shownV_ = volts_, settling_ = false;
  }
}

bool Battery::charging() const {
  // (Only the charger's voltage: the voltage also rises for a few minutes after the charger comes off, which the learner's
  // rising-voltage check takes for charging and which must not show as charging.)
  return volts_ >= 2.5f && volts_ >= g_cfg.battChargeV;
}

float batteryVoltsFromMv(float mv) { return mv / 1000.0f * g_cfg.battDivider * g_cfg.battCal; }

float batteryFilter(float prev, float v) { return prev == 0 ? v : prev + (v - prev) * 0.2f; }

namespace {
// A typical LiPo discharge curve: share of the charge left at each voltage, 4.20 V counted as all of it.
float typicalCurve(float volts) {
  const float kCurve[][2] = {{4.20f, 100}, {4.00f, 80}, {3.90f, 65}, {3.80f, 50}, {3.75f, 40},
                             {3.70f, 30},  {3.65f, 20}, {3.60f, 12}, {3.50f, 5},  {3.30f, 0}};
  const int n = sizeof(kCurve) / sizeof(kCurve[0]);
  if (volts >= kCurve[0][0]) return 100;
  for (int i = 1; i < n; ++i) {
    if (volts >= kCurve[i][0]) {
      float t = (volts - kCurve[i][0]) / (kCurve[i - 1][0] - kCurve[i][0]);
      return kCurve[i][1] + t * (kCurve[i - 1][1] - kCurve[i][1]);
    }
  }
  return 0;
}
}  // namespace

float batteryCurvePct(float volts) {
  // The typical curve rescaled so that the "full" voltage setting (a full battery off the charger) is 100%.
  const float full = typicalCurve(g_cfg.battFullV);
  if (full <= 0) return 0;
  return fminf(100.0f, 100.0f * typicalCurve(volts) / full);  // never above 100%
}

int Battery::percent() const {
  if (g_cfg.battLearn && learner_.learned()) {
    float full = learner_.minutesAt(g_cfg.battFullV);
    if (full > 1.0f) return (int)constrain(lroundf(100.0f * learner_.minutesAt(shownV_) / full), 0L, 100L);
  }
  return (int)lroundf(batteryCurvePct(shownV_));
}

int Battery::minutesLeftOrUnknown() const {
  if (!g_cfg.battLearn || charging()) return -1;
  return learner_.minutesLeft(shownV_);
}
