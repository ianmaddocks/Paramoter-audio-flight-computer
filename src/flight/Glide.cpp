#include "Glide.h"

#include <Arduino.h>

#include "Settings.h"

namespace {
constexpr float kMinSinkMs = 0.15f;  // less average descent than this is level flight: no ratio
constexpr float kMaxRatio = 50.0f;   // reported as at most this (the page shows ">50")
}  // namespace

void Glide::update(uint32_t nowMs, const NavState& nav) {
  if (!nav.flying) {  // nothing carries over from one flight to the next
    count_ = head_ = 0;
    sumSpeed_ = sumSink_ = 0;
    sumN_ = 0;
    started_ = false;
    return;
  }
  if (!started_) {
    started_ = true;
    binStartMs_ = nowMs;
  }
  if (nav.fix && nav.speedOk) {
    sumSpeed_ += nav.speedMs;
    sumSink_ += -nav.varioMs;
    ++sumN_;
  }
  if (nowMs - binStartMs_ >= 1000) {
    binStartMs_ = nowMs;
    if (sumN_ > 0) {
      bins_[head_] = {nowMs, sumSpeed_ / sumN_, sumSink_ / sumN_};
      head_ = (head_ + 1) % kMaxBins;
      if (count_ < kMaxBins) ++count_;
    }
    sumSpeed_ = sumSink_ = 0;
    sumN_ = 0;
  }
}

float Glide::ratioOver(uint32_t nowMs, int seconds, int minBins) const {
  float speed = 0, sink = 0;
  int n = 0;
  for (int i = 0; i < count_; ++i) {  // newest first
    const Bin& b = bins_[(head_ - 1 - i + kMaxBins) % kMaxBins];
    if (nowMs - b.endMs > (uint32_t)(seconds + 1) * 1000) break;
    speed += b.speedMs;
    sink += b.sinkMs;
    ++n;
  }
  if (n < minBins) return NAN;
  speed /= n;
  sink /= n;
  if (sink < kMinSinkMs) return NAN;
  return fminf(speed / sink, kMaxRatio);
}

void Glide::learn(uint32_t nowMs, const NavState& nav, bool engineOff, bool airspeedMeasured, float airspeedMs) {
  if (!nav.flying) {  // nothing carries over from one flight to the next
    airAvg_ = sinkAvg_ = 0;
    learnSecs_ = 0;
    offSinceMs_ = 0;
    return;
  }
  if (!engineOff) {
    offSinceMs_ = 0;
    return;
  }
  if (!offSinceMs_) offSinceMs_ = nowMs ? nowMs : 1;
  if (nowMs - lastLearnMs_ < 1000) return;
  lastLearnMs_ = nowMs;
  const float sink = -nav.varioMs;
  if (nowMs - offSinceMs_ < 10000 || !airspeedMeasured || !nav.fix || !nav.speedOk) return;
  if (sink < 0.4f || sink > 3.0f || airspeedMs < 5.0f) return;
  const float a = learnSecs_ == 0 ? 1.0f : 1.0f / (learnSecs_ < 60 ? learnSecs_ + 1 : 60);
  airAvg_ += (airspeedMs - airAvg_) * a;
  sinkAvg_ += (sink - sinkAvg_) * a;
  ++learnSecs_;
}

float Glide::learnedRatio() const {
  if (learnSecs_ < 45 || sinkAvg_ < 0.1f) return 0;
  return fminf(fmaxf(airAvg_ / sinkAvg_, 0.7f * g_cfg.glideRatio), 1.3f * g_cfg.glideRatio);
}

float Glide::shortRatio(uint32_t nowMs) const { return ratioOver(nowMs, g_cfg.glideShortS, 1); }

float Glide::longRatio(uint32_t nowMs) const {
  return ratioOver(nowMs, g_cfg.glideLongS, max(3, (int)g_cfg.glideLongS / 4));
}
