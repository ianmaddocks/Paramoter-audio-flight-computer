#pragma once
#include <FS.h>

#include "nav/Nav.h"

struct GpsData;

#if PV_TEST
// Test build: smaller limits so that making room can be tested in minutes (0 = the normal value).
namespace igctest {
void set(uint32_t segBytes, uint32_t minFree, uint32_t keepFree);
}
#endif

// Writes a 1 Hz IGC track to /logs on LittleFS from takeoff to landing. Until then it keeps the
// last few seconds of fixes in a RAM ring buffer (never flash) and writes them at the start of
// the log, so the file does not miss the takeoff run. IGC records need a time of day, which comes from the GPS (or the phone
// or watch). If it is not known yet at takeoff, the samples are kept in a small temporary file with the vario's own clock
// (milliseconds since power-up); when the time arrives, the log is written with every sample's time worked out backwards, so
// the whole flight is in it. If the time never arrives, nothing is kept (no GPS fitted, or no reception all flight).
//
// The file is a normal IGC file (any viewer reads it) that also holds what the Flight screen shows, so the screen can be
// replayed from it: every B record ends with the engine RPM and the two volumes actually applied (declared by an I record:
// extensions RPM, VVL = vario volume %, SVL = speech volume %), and a comment record LXPVD every 5 s carries the slow values
// (flags, wind, battery, satellites, HDOP, noise, and the two volume settings). Header comment records give the
// ground height (LXPVGND) and the landing zone (LXPVLZ); LXPVSTART marks the takeoff (the pre-takeoff history comes first)
// and LXPVEND the landing. Ground speed, track, vario and glide are worked out by the replay from the fixes.
class IgcLogger {
 public:
  void start(const GpsData& gps);
  void update(const NavState& nav, const GpsData& gps);
  void stop();
  bool active() const { return (bool)file_ || rawOn_; }

  // Longest pre-takeoff history that can be kept (the setting is clamped to this).
  static constexpr int kMaxPreSamples = 120;

 private:
  // One 1 Hz fix, stored compactly (position in 0.001 minute units, as written to the file).
  struct Sample {
    uint32_t epoch;  // UTC seconds since 1970, 0 = the time was not known yet
    uint32_t ms;     // the vario's own clock (millis) when taken: places a sample whose time came later
    uint8_t sats;
    uint16_t rpm;
    uint8_t vVol, sVol;  // the volumes being applied (setting plus the loudness adjustment), percent
    bool valid;
    int32_t latMin, lonMin;
    int32_t altStd, altGps;
  };

  void open(const GpsData& gps, uint32_t nowMs);
  void beginRaw();
  void appendRaw(const Sample& s);
  void openSegment();
  void rollSegment();
  void writeSlow(const NavState& nav);
  void writeSample(const Sample& s);  // its time from epoch, or from ms against baseEpoch_/baseMs_
  void pushPre(const Sample& s);

  File file_;
  char id_[24] = "";             // the flight: yymmdd-hhmmss
  char activePiece_[32] = "";    // the stretch being written
  int seg_ = 0;
  uint32_t lastSlowMs_ = 0;
  uint32_t lastSpaceCheckMs_ = 0;
  bool pending_ = false;  // flight started, file not yet opened (waiting for a time)
  File raw_;              // while pending: the samples so far, as they are, in /untimed.bin
  bool rawOn_ = false;
  int rawPre_ = 0;        // how many of them are the history before takeoff
  uint32_t rawBytes_ = 0;
  uint32_t baseEpoch_ = 0, baseMs_ = 0;  // the time known at one moment, to place the samples that had none
  uint32_t lastRecordMs_ = 0;
  uint32_t lastFlushMs_ = 0;
  double lastLat_ = 0, lastLon_ = 0;
  Sample pre_[kMaxPreSamples];
  int preHead_ = 0;   // index of the oldest sample
  int preCount_ = 0;
};
