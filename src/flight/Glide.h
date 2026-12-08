#pragma once
#include <math.h>
#include <stdint.h>

#include "nav/Nav.h"

// Glide ratio actually being achieved over the ground: ground distance covered per unit of
// height lost (7.0 = 7 m forward for every 1 m of descent), for the Glide ratio tile.
//
// Ground speed (GPS) and sink rate (barometer vario) are each averaged over a window and then
// divided; averaging the ratio itself would be dominated by moments when the sink is close to
// zero. Two windows are reported, the short one (default 1 s) as the main value and the long
// one (default 60 s) as the steadier figure; both are set in the Glide settings.
//
// Only in flight with a trustworthy GPS speed does anything count. A window with no net descent
// (level or climbing) has no glide ratio and reports NAN, as does one with too little data.
// A long window that includes a climb gives the overall figure: distance covered per height lost
// net of the climb.
class Glide {
 public:
  static constexpr int kMaxBins = 120;  // one per second: the longest window

  // Call every flight-logic tick.
  void update(uint32_t nowMs, const NavState& nav);

  // Average over the short / long window, NAN when not gliding or not enough data yet.
  float shortRatio(uint32_t nowMs) const;
  float longRatio(uint32_t nowMs) const;

  // Still-air glide measured in this flight: the airspeed (from the wind fit) over the sink rate, averaged over the seconds
  // of steady engine-off descent (engine off for 10 s or more, sinking 0.4 to 3 m/s). Slow averaging (about a minute of such
  // flight), so a bit of lift or sink does not move it. Call every tick; engineOff must be false when the engine state is unknown.
  void learn(uint32_t nowMs, const NavState& nav, bool engineOff, bool airspeedMeasured, float airspeedMs);
  // The measured ratio kept within 70 to 130 % of the one in the settings, or 0 until about 45 s of such flight have been seen.
  float learnedRatio() const;

 private:
  struct Bin {
    uint32_t endMs;
    float speedMs;  // mean ground speed over the second
    float sinkMs;   // mean sink rate (positive = descending)
  };

  float ratioOver(uint32_t nowMs, int seconds, int minBins) const;

  Bin bins_[kMaxBins];
  int head_ = 0;   // next slot to write
  int count_ = 0;
  bool started_ = false;
  uint32_t binStartMs_ = 0;
  float sumSpeed_ = 0, sumSink_ = 0;
  int sumN_ = 0;

  uint32_t lastLearnMs_ = 0, offSinceMs_ = 0;
  float airAvg_ = 0, sinkAvg_ = 0;
  int learnSecs_ = 0;
};
