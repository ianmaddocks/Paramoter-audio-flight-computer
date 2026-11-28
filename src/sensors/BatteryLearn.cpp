#include "BatteryLearn.h"

#include <Arduino.h>
#include <Preferences.h>

#include "Log.h"
#include "Settings.h"

namespace {
constexpr uint32_t kNone = 0xFFFFFFFFu;
constexpr uint32_t kTableMagic = 0x42544C32;    // "BTL2": minutes down to 3.00 V
constexpr uint32_t kSessionMagic = 0x42535332;  // "BSS2"
constexpr uint32_t kSaveEveryS = 300;
constexpr float kRechargedRiseV = 0.06f;   // voltage this far above the deepest edge = recharged
constexpr uint32_t kFlatMv = 3350;         // last voltage seen at or below this = the battery was run down
constexpr float kBlend = 0.3f;             // weight of a new measurement

// Minutes left down to 3.00 V at each edge, 4.10 V first: the average of three measured discharges of the vario's own
// battery (26 to 28 Nov 2026, 7 to 24 C), which ran 4 to 4 3/4 hours.
constexpr float kMeasured[BatteryLearner::kEdges] = {265, 262, 255, 210, 185, 160, 125, 85, 65, 50, 45, 36,
                                                     28,  20,  13,  10,  8,   6,   4,   2,  1,  0,  0};

struct TableBlob {
  uint32_t magic;
  uint32_t mask;
  float minutes[BatteryLearner::kEdges];
};
struct SessionBlob {
  uint32_t magic;
  uint32_t sessionS;
  uint32_t lastMv;
  uint32_t cross[BatteryLearner::kEdges];
};
}  // namespace

void BatteryLearner::begin(bool persist) {
  persist_ = persist;
  for (auto& c : cross_) c = kNone;
  fillDefaults();
  if (!persist_) return;
  loadTable();
  loadSession();
}

// The measured curve, scaled to the configured full-battery runtime: used for edges with no measurement of this vario's
// own yet.
void BatteryLearner::fillDefaults() {
  const float scale = (float)g_cfg.battRunMin / kMeasured[0];
  for (int i = 0; i < kEdges; ++i) {
    if (learnedMask_ & (1u << i)) continue;
    table_[i] = kMeasured[i] * scale;
  }
  enforceMonotonic();
}

void BatteryLearner::enforceMonotonic() {
  for (int i = 1; i < kEdges; ++i) table_[i] = min(table_[i], table_[i - 1]);
}

void BatteryLearner::loadTable() {
  Preferences p;
  if (!p.begin("battlrn", true)) return;
  TableBlob b;
  if (p.getBytesLength("tbl") == sizeof(b) && p.getBytes("tbl", &b, sizeof(b)) == sizeof(b) &&
      b.magic == kTableMagic) {
    learnedMask_ = b.mask;
    for (int i = 0; i < kEdges; ++i) {
      if (learnedMask_ & (1u << i)) table_[i] = b.minutes[i];
    }
    fillDefaults();
    LOGD("BATL", "loaded learned table, %d edges measured", __builtin_popcount(learnedMask_));
  }
  p.end();
}

void BatteryLearner::saveTable() {
  if (!persist_) return;
  Preferences p;
  if (!p.begin("battlrn", false)) return;
  TableBlob b;
  b.magic = kTableMagic;
  b.mask = learnedMask_;
  for (int i = 0; i < kEdges; ++i) b.minutes[i] = table_[i];
  p.putBytes("tbl", &b, sizeof(b));
  p.end();
}

void BatteryLearner::loadSession() {
  Preferences p;
  if (!p.begin("battlrn", true)) return;
  SessionBlob b;
  if (p.getBytesLength("ses") == sizeof(b) && p.getBytes("ses", &b, sizeof(b)) == sizeof(b) &&
      b.magic == kSessionMagic) {
    sessionS_ = b.sessionS;
    lastMv_ = b.lastMv;
    for (int i = 0; i < kEdges; ++i) cross_[i] = b.cross[i];
    lastSaveS_ = sessionS_;
  }
  p.end();
}

void BatteryLearner::saveSession() {
  lastSaveS_ = sessionS_;
  if (!persist_) return;
  Preferences p;
  if (!p.begin("battlrn", false)) return;
  SessionBlob b;
  b.magic = kSessionMagic;
  b.sessionS = sessionS_;
  b.lastMv = lastMv_;
  for (int i = 0; i < kEdges; ++i) b.cross[i] = cross_[i];
  p.putBytes("ses", &b, sizeof(b));
  p.end();
  lastSaveS_ = sessionS_;
}

void BatteryLearner::resetSession() {
  for (auto& c : cross_) c = kNone;
  sessionS_ = 0;
  saveSession();
}

int BatteryLearner::lowestEdge() const {
  for (int i = kEdges - 1; i >= 0; --i) {
    if (cross_[i] != kNone) return i;
  }
  return -1;
}

// The previous discharge is over (battery recharged). If it ran the battery down, every edge it crossed tells how long
// the battery lasted from that voltage down to 3.00 V (the last edge). A run that ended a little above that is carried
// on by what the table says was left.
void BatteryLearner::finishSession(bool died) {
  if (!died) return;
  uint32_t endS = cross_[kEdges - 1];
  if (endS == kNone) endS = sessionS_ + (uint32_t)(minutesAt(lastMv_ / 1000.0f) * 60.0f);
  int used = 0;
  for (int i = 0; i < kEdges; ++i) {
    if (cross_[i] == kNone || cross_[i] > endS) continue;
    float minutes = (endS - cross_[i]) / 60.0f;
    if (learnedMask_ & (1u << i)) table_[i] += (minutes - table_[i]) * kBlend;
    else table_[i] = minutes;
    learnedMask_ |= 1u << i;
    ++used;
  }
  if (!used) return;
  enforceMonotonic();
  saveTable();
  LOGI("BATL", "discharge learned: %d edges, ran %lu min, from 4.10 V table now %.0f min", used,
       (unsigned long)(endS / 60), table_[0]);
}

void BatteryLearner::update(float volts, uint32_t nowMs) {
  if (volts < 2.5f) return;  // no battery (USB powered)
  if (!lastMs_) {
    lastMs_ = nowMs;
    prevV_ = refV_ = volts;
    refMs_ = nowMs;
    return;
  }
  uint32_t dt = (nowMs - lastMs_ + 500) / 1000;
  lastMs_ = nowMs;
  if (dt > 5) dt = 5;

  if (!checked_) {
    checked_ = true;
    int lo = lowestEdge();
    // A flat vario put on charge starts up while the voltage is still low, so "recharged" cannot be required of a run
    // that clearly reached the end: waiting for it would see the voltage rise, take that for charging and drop the run.
    const bool flat = lastMv_ > 0 && lastMv_ <= kFlatMv;
    if (lo >= 0 && (flat || volts > edgeV(lo) + kRechargedRiseV)) {
      LOGI("BATL", "last discharge over: ended at %.2f V, now %.2f V", lastMv_ / 1000.0f, volts);
      finishSession(flat);
      resetSession();
    }
  }

  sessionS_ += dt;
  lastMv_ = (uint32_t)lroundf(volts * 1000.0f);

  // A voltage rising over a minute means it is being charged: nothing learned meanwhile.
  if (nowMs - refMs_ >= 60000) {
    if (volts - refV_ >= 0.005f) chargingUntilMs_ = nowMs + 180000;
    refV_ = volts;
    refMs_ = nowMs;
  }
  charging_ = (int32_t)(chargingUntilMs_ - nowMs) > 0;
  if (charging_) {
    if (lowestEdge() >= 0) resetSession();
    prevV_ = volts;
    return;
  }

  bool changed = false;
  for (int i = 0; i < kEdges; ++i) {
    float thr = edgeV(i) - 0.005f;
    if (cross_[i] == kNone && prevV_ > thr && volts <= thr) {
      cross_[i] = sessionS_;
      changed = true;
      LOGD("BATL", "crossed %.2f V after %lu s", edgeV(i), (unsigned long)sessionS_);
    }
  }
  prevV_ = volts;
  if (changed || sessionS_ - lastSaveS_ >= kSaveEveryS) saveSession();
}

float BatteryLearner::minutesAt(float volts) const {
  if (volts >= edgeV(0)) return table_[0];
  for (int i = 1; i < kEdges; ++i) {
    if (volts >= edgeV(i)) {
      float t = (volts - edgeV(i)) / (edgeV(i - 1) - edgeV(i));
      return table_[i] + t * (table_[i - 1] - table_[i]);
    }
  }
  return table_[kEdges - 1];
}

int BatteryLearner::minutesLeft(float volts) const {
  if (volts < 2.5f || charging_ || !checked_) return -1;
  return (int)lroundf(minutesAt(volts));
}

#if PV_TEST
void BatteryLearner::rebootForTest() {
  lastMs_ = 0;
  checked_ = false;
  charging_ = false;
  chargingUntilMs_ = 0;
  refMs_ = 0;
}

void batteryLearnSelfTest() {
  static BatteryLearner b;
  b = BatteryLearner();
  b.begin(false);
  uint32_t ms = 1000;
  // Linear discharge v0 -> v1 over the given time at one sample a second, stopping at stopV.
  auto discharge = [&](float v0, float v1, uint32_t seconds, float stopV) {
    for (uint32_t i = 0; i <= seconds; ++i) {
      float v = v0 + (v1 - v0) * (float)i / (float)seconds;
      if (v <= stopV) return;
      b.update(v, ms);
      ms += 1000;
    }
  };
  auto recharge = [&]() {
    b.rebootForTest();
    b.update(4.15f, ms);
    ms += 1000;
    b.update(4.15f, ms);
    ms += 1000;
  };
  float def410 = b.minutesAt(4.10f);
  discharge(4.12f, 2.98f, 14400, 0.0f);  // 4 hours, until flat
  recharge();
  float m410 = b.minutesAt(4.10f), m375 = b.minutesAt(3.75f);
  bool learned = b.learned();
  discharge(4.12f, 2.98f, 7200, 3.75f);  // twice as fast, looked at part way: the table is not rescaled
  int left375 = b.minutesLeft(3.75f);
  discharge(3.75f, 2.98f, 4863, 0.0f);
  recharge();
  float m410b = b.minutesAt(4.10f);
  for (int i = 0; i < 300; ++i) {  // rising voltage = on charge
    b.update(3.80f + 0.1f * i / 300.0f, ms);
    ms += 1000;
  }
  int charging = b.minutesLeft(3.90f);
  // Run flat, then started again on charge while still low: the run must count at that start-up.
  b = BatteryLearner();
  b.begin(false);
  discharge(4.12f, 3.28f, 3600, 0.0f);
  b.rebootForTest();
  for (int i = 0; i < 2; ++i) {
    b.update(2.85f, ms);
    ms += 1000;
  }
  bool flatBoot = b.learned();
  LOGI("BATL", "selftest default410=%.1f learned=%d m410=%.1f m375=%.1f left375=%d m410b=%.1f charging=%d flatboot=%d",
       def410, learned, m410, m375, left375, m410b, charging, flatBoot);
}
#endif
