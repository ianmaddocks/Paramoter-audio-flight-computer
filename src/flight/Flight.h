#pragma once
#include "flight/FlightStore.h"
#include "nav/Nav.h"

class Baro;
struct GpsData;

enum class FlightEvent : uint8_t { None, Takeoff, Landing, Resumed };

// Fuses baro + GPS altitude, tracks the ground/LZ reference and detects takeoff and landing.
// On the ground a GPS left still (on a window sill, in a car park) can report a speed of 10 m/s or more for a few seconds,
// even from a good fix, while the position only wanders back and forth. Real movement takes the position along: over
// a few seconds the distance covered is close to what the reported speed says. This keeps a second of positions and
// says whether they bear the speed out.
class MovedCheck {
 public:
  static constexpr uint32_t kWindowMs = 3000;  // distance looked at over this long
  static constexpr float kMinShare = 0.5f;     // at least this share of speed x time must have been covered
  void add(uint32_t nowMs, double lat, double lon, float speedMs);
  // True when the position over the last kWindowMs moved at least kMinShare of what the reported speeds say.
  // False when there is not yet kWindowMs of positions.
  bool confirms(uint32_t nowMs) const;
  void reset() { n_ = 0; }

 private:
  static constexpr int kSize = 8;  // one a second
  struct Sample {
    uint32_t ms;
    double lat, lon;
    float speedMs;
  };
  Sample s_[kSize];
  int head_ = 0, n_ = 0;
};

class Flight {
 public:
  FlightEvent update(uint32_t nowMs, const Baro& baro, const GpsData& gps, NavState& out);

  // Does the data say the aircraft is standing still on the ground? With a trusted GPS ground speed it
  // is the speed. Without one (no fix, a weak fix, a stale fix) the speed says nothing, so the evidence
  // is a steady barometer (no climb or sink) AND a height above the landing zone under maxAglM; with
  // no barometer either there is no evidence and the answer is no. Level flight with the GPS lost is
  // therefore never taken for a landing.
  static bool looksStill(bool speedOk, float speedMs, float landingSpeedMs, bool baroOk, float varioMs, float aglM,
                         float maxAglM);

  // How long (ms) the aircraft must have looked still before it counts as landed; 0 when it does not look still now.
  //   * trusted GPS ground speed under landingSpeedMs: landingTimeMs when near the ground (under nearGroundM above the
  //     landing zone), highMult times that when higher. A paramotor holding station in a strong headwind has a ground
  //     speed near zero and is level too, so higher up it has to stay still for much longer than a pilot on the ground
  //     (F10). With highMult 1 it is the old rule.
  //   * no trusted speed: looksStill() above, for twice landingTimeMs.
  static uint32_t landingHoldMs(bool speedOk, float speedMs, float landingSpeedMs, bool baroOk, float varioMs, float aglM,
                                float nearGroundM, uint32_t landingTimeMs, int highMult);

  bool takeoffCourseValid() const { return takeoffCourseValid_; }
  float takeoffCourseDeg() const { return takeoffCourseDeg_; }

  void exportState(FlightRecord& rec) const;
  // Restores a saved record at boot; a saved flight is reported as FlightEvent::Resumed.
  void importState(const FlightRecord& rec, uint32_t nowMs);
  void addFlightTime(uint32_t seconds) { takeoffMs_ -= seconds * 1000; }
  // Drops a restored flight that turned out to be stale, without a landing event.
  void abandonFlight();
  // "Reset LZ": the ground is here. Height above ground restarts at zero (and the automatic landing zone moves here, when there
  // is a position). Only on the ground: false while flying.
  bool zeroAgl(const NavState& nav);

 private:
  bool resumePending_ = false;
  bool flying_ = false;
  uint32_t lastMs_ = 0;
  uint32_t takeoffMs_ = 0;
  uint32_t lastFlightTimeS_ = 0;

  float offset_ = 0;  // GPS MSL minus baro standard altitude
  bool offsetInit_ = false;
  float lastAlt_ = 0;

  bool groundValid_ = false;
  float groundAlt_ = 0;
  bool groundStdValid_ = false;
  float groundStd_ = 0;  // baro-only ground reference for takeoff height gain
  bool bootZeroed_ = false;  // the ground reference has been taken at power-up
  bool autoLzValid_ = false;
  double autoLzLat_ = 0, autoLzLon_ = 0;

  MovedCheck moved_;
  uint32_t fastSinceMs_ = 0;
  float courseE_ = 0, courseN_ = 0;
  uint32_t stillSinceMs_ = 0;
  bool takeoffCourseValid_ = false;
  float takeoffCourseDeg_ = 0;
};
