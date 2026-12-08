#include "Flight.h"

#include <Arduino.h>

#include "Log.h"
#include "Settings.h"
#include "nav/Geo.h"
#include "sensors/Baro.h"
#include "sensors/GpsData.h"

namespace {
constexpr float kStillSpeedMs = 2.0f;
constexpr float kOffsetTauS = 120.0f;
constexpr float kGroundTauS = 5.0f;
constexpr int kMinAltSats = 6;
constexpr float kMinGpsAltM = -500.0f;
constexpr float kMaxGpsAltM = 9000.0f;
constexpr float kMaxDatumJumpM = 200.0f;  // GPS altitude this far from the baro datum is rejected
constexpr uint32_t kNoSpeedMinHoldMs = 60000;  // steady height without a GPS speed: at least this long before it counts as landed
}  // namespace

void MovedCheck::add(uint32_t nowMs, double lat, double lon, float speedMs) {
  if (n_ && nowMs - s_[(head_ + kSize - 1) % kSize].ms < 1000) return;  // one a second
  s_[head_] = {nowMs, lat, lon, speedMs};
  head_ = (head_ + 1) % kSize;
  if (n_ < kSize) ++n_;
}

bool MovedCheck::confirms(uint32_t nowMs) const {
  // The newest sample at least kWindowMs old (and not stale), and the mean reported speed since.
  float sum = 0;
  int count = 0;
  for (int i = 1; i <= n_; ++i) {
    const Sample& a = s_[(head_ + kSize - i) % kSize];
    const uint32_t age = nowMs - a.ms;
    if (age > kWindowMs + 3000) break;  // a gap in the positions: not enough to go on
    sum += a.speedMs;
    ++count;
    if (age >= kWindowMs && i > 1) {
      const Sample& b = s_[(head_ + kSize - 1) % kSize];
      const float expected = sum / count * (b.ms - a.ms) / 1000.0f;
      return geo::distanceM(a.lat, a.lon, b.lat, b.lon) >= kMinShare * expected;
    }
  }
  return false;
}

bool Flight::looksStill(bool speedOk, float speedMs, float landingSpeedMs, bool baroOk, float varioMs, float aglM,
                        float maxAglM) {
  if (speedOk) return speedMs < landingSpeedMs;
  return baroOk && fabsf(varioMs) < 0.3f && aglM < maxAglM;
}

uint32_t Flight::landingHoldMs(bool speedOk, float speedMs, float landingSpeedMs, bool baroOk, float varioMs, float aglM,
                               float nearGroundM, uint32_t landingTimeMs, int highMult) {
  if (!looksStill(speedOk, speedMs, landingSpeedMs, baroOk, varioMs, aglM, nearGroundM)) return 0;
  // No trusted speed: twice the landing time, and never under a minute, so a short "Landed after" chosen for a GPS vario cannot make a
  // vario without GPS call a landing after a few seconds of steady height.
  if (!speedOk) return landingTimeMs * 2 > kNoSpeedMinHoldMs ? landingTimeMs * 2 : kNoSpeedMinHoldMs;
  if (highMult < 1) highMult = 1;
  return aglM < nearGroundM ? landingTimeMs : landingTimeMs * (uint32_t)highMult;
}

FlightEvent Flight::update(uint32_t now, const Baro& baro, const GpsData& gps, NavState& n) {
  FlightEvent ev = FlightEvent::None;
  float dt = lastMs_ ? (now - lastMs_) / 1000.0f : 0.1f;
  lastMs_ = now;

  n.ms = now;
  n.fix = gps.fix;
  n.sats = gps.sats;
  n.hdop = gps.hdop;
  n.speedOk = false;
  if (n.fix) {
    n.lat = gps.lat;
    n.lon = gps.lon;
    // A weak fix (few satellites, poor accuracy) reports speed noise of tens of km/h while
    // stationary: only trust speed and course from a decent fix.
    bool speedOk = n.sats >= kMinAltSats && n.hdop < 3.0f;
    n.speedOk = speedOk;
    n.speedMs = speedOk ? gps.speedMs : 0.0f;
    if (speedOk) n.trackDeg = gps.courseDeg;
  } else {
    n.speedMs = 0;
  }
  n.gpsGood = n.fix && n.sats >= g_cfg.readyMinSats && n.hdop <= g_cfg.readyMaxHdop && gps.steady;
  // On the ground a speed is only believed from a good fix (the ready-to-fly satellites and accuracy, no recent jump)
  // whose position has actually moved with it (MovedCheck); otherwise it counts as standing still. This keeps a still
  // vario from showing a speed and direction arrows, and from starting a takeoff, on GPS noise. In flight the speed
  // is used as it comes.
  if (!flying_) {
    if (n.fix) moved_.add(now, n.lat, n.lon, gps.speedMs);
    if (n.speedMs >= 1.0f && (!n.gpsGood || !moved_.confirms(now))) n.speedMs = 0;
  }
  // A weak fix (indoors, few satellites) can report absurd altitudes (tens of km): only trust GPS
  // altitude from a decent fix, within a believable range, and, once the baro datum is set,
  // close to what the baro implies.
  bool gpsAltOk = n.fix && gps.altValid && n.hdop < 3.0f && n.sats >= kMinAltSats &&
                  gps.altM > kMinGpsAltM && gps.altM < kMaxGpsAltM;
  if (gpsAltOk && offsetInit_ && n.baroOk && fabsf(gps.altM - n.altStdM - offset_) > kMaxDatumJumpM) gpsAltOk = false;
  if (gpsAltOk) n.gpsAltM = gps.altM;

  n.baroOk = baro.ok();
  n.pressurePa = baro.pressurePa();
  n.tempC = baro.tempC();
  n.altStdM = baro.altStdM();
  n.varioMs = n.baroOk && baro.settled() ? baro.varioMs() : 0.0f;

  // Baro gives smooth relative altitude; GPS slowly removes its drift and sets the MSL datum.
  if (n.baroOk && gpsAltOk) {
    float target = n.gpsAltM - n.altStdM;
    if (!offsetInit_) {
      float delta = target - offset_;
      offset_ = target;
      offsetInit_ = true;
      if (groundValid_) groundAlt_ += delta;
      LOGI("FLT", "GPS altitude datum set: baro offset %.1f m", offset_);
    } else {
      offset_ += (target - offset_) * fminf(1.0f, dt / kOffsetTauS);
    }
  }
  float alt = n.baroOk ? n.altStdM + offset_ : (gpsAltOk ? n.gpsAltM : lastAlt_);
  lastAlt_ = alt;
  n.altMslM = alt;

  bool still = !n.fix || n.speedMs < kStillSpeedMs;
  // The ground reference follows slow pressure drift but must not follow the aircraft. GPS speed
  // says when it is moving; without that (no GPS, or a launch into wind at walking pace) a steady
  // climb or sink does. Otherwise the reference trails a climb by only a few metres and a
  // take-off is never seen, and height above ground reads low afterwards.
  if (n.baroOk && fabsf(n.varioMs) >= g_cfg.groundHoldVarioMs) still = false;
  if (!flying_ && !bootZeroed_ && n.baroOk) {  // power-up: height above ground starts at zero here, not once the vario is judged still
    groundAlt_ = alt;
    groundValid_ = true;
    groundStd_ = n.altStdM;
    groundStdValid_ = true;
    bootZeroed_ = true;
    LOGI("FLT", "AGL zero taken at power-up");
  }
  if (!flying_) {
    if (still && (n.baroOk || gpsAltOk)) {
      if (!groundValid_) {
        groundAlt_ = alt;
        groundValid_ = true;
      } else {
        groundAlt_ += (alt - groundAlt_) * fminf(1.0f, dt / kGroundTauS);
      }
    }
    if (still && n.gpsGood) {
      autoLzLat_ = n.lat;
      autoLzLon_ = n.lon;
      autoLzValid_ = true;
    }
    if (still && n.baroOk) {
      if (!groundStdValid_) {
        groundStd_ = n.altStdM;
        groundStdValid_ = true;
      } else {
        groundStd_ += (n.altStdM - groundStd_) * fminf(1.0f, dt / kGroundTauS);
      }
    }

    bool fast = n.gpsGood && n.speedMs >= g_cfg.takeoffSpeedMs;
    if (fast) {
      if (!fastSinceMs_) {
        // The speed is only believed once the position has moved with it for MovedCheck::kWindowMs: the run started then.
        fastSinceMs_ = now > MovedCheck::kWindowMs ? now - MovedCheck::kWindowMs : 1;
        courseE_ = courseN_ = 0;
        LOGD("FLT", "takeoff speed reached (%.1f m/s), waiting for height gain", n.speedMs);
      }
      courseE_ += sinf(n.trackDeg * geo::kDegToRadF);
      courseN_ += cosf(n.trackDeg * geo::kDegToRadF);
    } else {
      if (fastSinceMs_) LOGD("FLT", "takeoff candidate ended after %lu ms", (unsigned long)(now - fastSinceMs_));
      fastSinceMs_ = 0;
    }
    // Pressure altitude only: a bad GPS altitude must not be able to fake a height gain.
    float gain = groundStdValid_ && n.baroOk ? n.altStdM - groundStd_ : groundValid_ ? alt - groundAlt_ : 0.0f;
    bool gpsTakeoff = fastSinceMs_ && now - fastSinceMs_ >= (uint32_t)max<int32_t>(g_cfg.takeoffTimeS * 1000, MovedCheck::kWindowMs + 1000) &&
                      gain >= g_cfg.takeoffGainM;
    bool baroOnlyTakeoff = !n.gpsGood && n.baroOk && gain >= g_cfg.baroTakeoffGainM;
    if (gpsTakeoff || baroOnlyTakeoff) {
      flying_ = true;
      takeoffMs_ = gpsTakeoff ? fastSinceMs_ : now;
      takeoffCourseValid_ = gpsTakeoff;
      takeoffCourseDeg_ = geo::vecBearing(courseE_, courseN_);
      stillSinceMs_ = 0;
      ev = FlightEvent::Takeoff;
      LOGI("FLT", "takeoff (%s): gain %.1f m, ground %.1f m MSL, LZ %.6f,%.6f",
           gpsTakeoff ? "gps" : "baro only", gain, groundAlt_, autoLzLat_, autoLzLon_);
    }
  }

  if (g_cfg.lzMode == LZ_MANUAL) {
    n.lzValid = g_cfg.lzLat != 0.0 || g_cfg.lzLon != 0.0;
    n.lzLat = g_cfg.lzLat;
    n.lzLon = g_cfg.lzLon;
    n.lzElevM = g_cfg.lzElevM;
  } else {
    n.lzValid = autoLzValid_;
    n.lzLat = autoLzLat_;
    n.lzLon = autoLzLon_;
    n.lzElevM = groundAlt_;
  }
  n.aglOk = g_cfg.lzMode == LZ_MANUAL || groundValid_;
  // Height above the ground from the barometer alone, against the pressure at the ground before take-off: the GPS height (which sets
  // the datum of alt) can be tens of metres out and move by that much in a flight, and was seen to make the height wrong by 30 m or
  // more. A manual landing zone is a height above sea level, so that one still goes by alt.
  if (g_cfg.lzMode != LZ_MANUAL && groundStdValid_ && n.baroOk) n.aglM = n.altStdM - groundStd_;
  else n.aglM = (g_cfg.lzMode == LZ_MANUAL || groundValid_) ? alt - n.lzElevM : 0.0f;

  if (flying_ && ev == FlightEvent::None) {
    const uint32_t needMs = landingHoldMs(n.speedOk, n.speedMs, g_cfg.landingSpeedMs, n.baroOk, n.varioMs, n.aglM,
                                          g_cfg.landingNoSpeedAglM, (uint32_t)g_cfg.landingTimeS * 1000, g_cfg.landingHighMult);
    const bool slow = needMs != 0;
    if (slow) {
      if (!stillSinceMs_) {
        stillSinceMs_ = now;
        LOGD("FLT", "landing candidate: gs %.1f m/s, agl %.1f m", n.speedMs, n.aglM);
      }
      if (now - stillSinceMs_ >= needMs) {
        flying_ = false;
        fastSinceMs_ = 0;
        groundValid_ = false;
        groundStdValid_ = false;
        ev = FlightEvent::Landing;
      }
    } else {
      stillSinceMs_ = 0;
    }
  }

  if (flying_) lastFlightTimeS_ = (now - takeoffMs_) / 1000;
  n.flying = flying_;
  n.flightTimeS = lastFlightTimeS_;
  if (resumePending_ && ev == FlightEvent::None) {
    resumePending_ = false;
    ev = FlightEvent::Resumed;
  }
  return ev;
}

void Flight::exportState(FlightRecord& r) const {
  r.flying = flying_;
  r.flightTimeS = lastFlightTimeS_;
  r.lzValid = autoLzValid_;
  r.lzLat = autoLzLat_;
  r.lzLon = autoLzLon_;
  r.groundValid = groundValid_;
  r.groundAltM = groundAlt_;
  r.offsetInit = offsetInit_;
  r.offsetM = offset_;
  r.takeoffCourseValid = takeoffCourseValid_;
  r.takeoffCourseDeg = takeoffCourseDeg_;
}

void Flight::importState(const FlightRecord& r, uint32_t now) {
  autoLzValid_ = r.lzValid;
  autoLzLat_ = r.lzLat;
  autoLzLon_ = r.lzLon;
  if (!r.flying) return;
  flying_ = true;
  groundValid_ = r.groundValid;
  groundAlt_ = r.groundAltM;
  offset_ = r.offsetM;
  offsetInit_ = r.offsetInit;
  takeoffMs_ = now - r.flightTimeS * 1000;
  lastFlightTimeS_ = r.flightTimeS;
  takeoffCourseValid_ = r.takeoffCourseValid;
  takeoffCourseDeg_ = r.takeoffCourseDeg;
  stillSinceMs_ = 0;
  resumePending_ = true;
}

bool Flight::zeroAgl(const NavState& n) {
  if (flying_ || !n.baroOk) return false;
  groundAlt_ = lastAlt_;
  groundValid_ = true;
  groundStd_ = n.altStdM;
  groundStdValid_ = true;
  bootZeroed_ = true;
  if (n.fix) {
    autoLzLat_ = n.lat;
    autoLzLon_ = n.lon;
    autoLzValid_ = true;
  }
  return true;
}

void Flight::abandonFlight() {
  flying_ = false;
  groundValid_ = false;
  groundStdValid_ = false;
  fastSinceMs_ = 0;
  stillSinceMs_ = 0;
  resumePending_ = false;
}
