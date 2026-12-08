#include "IgcLogger.h"
#include "Log.h"

#include <LittleFS.h>
#include <time.h>

#include <algorithm>
#include <vector>

#include "App.h"
#include "audio/Audio.h"
#include "LogStore.h"
#include "Hardware.h"
#include "Settings.h"
#include "sensors/GpsData.h"
#include "audio/Volume.h"
#include "sensors/Mic.h"

namespace {
// Free space kept for a new flight when it starts (about 20 minutes of recording) and while it is recorded (checked every 30 s).
// Space is made as logstore::makeRoom says: logs of earlier days first, then today's thinned, then today's older logs, and
// last the start of this flight is trimmed: a flight never stops recording for want of room.
constexpr size_t kMinFreeBytes = 60 * 1024;
constexpr size_t kKeepFreeInFlight = 40 * 1024;
constexpr size_t kStopFreeBytes = 3 * 1024;       // under this even trimming found nothing to free (nothing but the stretch being written is left)
constexpr uint32_t kSegmentBytes = 32 * 1024;     // a stretch of a flight: about 10 minutes
const char* kDir = "/logs";
const char* kRawPath = "/untimed.bin";               // outside /logs: it is not a log
constexpr uint32_t kRawMaxBytes = 64 * 1024;          // about 30 minutes of samples waiting for a time

// UTC seconds since 1970 of the GPS (or phone) date and time.
uint32_t epochOf(const GpsData& g) {
  int y = g.year, m = g.month, d = g.day;
  y -= m <= 2;
  const int era = y / 400;
  const int yoe = y - era * 400;
  const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  const int32_t days = era * 146097 + doe - 719468;
  return (uint32_t)days * 86400u + g.hour * 3600u + g.minute * 60u + g.second;
}
bool timeKnown(const GpsData& g) { return g.timeValid && g.dateValid; }
uint32_t gSegBytes = kSegmentBytes;
size_t gMinFree = kMinFreeBytes, gKeepFree = kKeepFreeInFlight;
}  // namespace

#if PV_TEST
namespace igctest {
void set(uint32_t segBytes, uint32_t minFree, uint32_t keepFree) {
  gSegBytes = segBytes ? segBytes : kSegmentBytes;
  gMinFree = minFree ? minFree : kMinFreeBytes;
  gKeepFree = keepFree ? keepFree : kKeepFreeInFlight;
}
}  // namespace igctest
#endif

void IgcLogger::start(const GpsData& gps) {
  if (!g_cfg.igcEnabled || file_ || rawOn_) return;
  // An IGC record needs the time of day. If it is not known yet (the GPS has not got it, and no phone or watch gave it), the flight
  // is kept as it is in a temporary file, with the vario's own clock, and the log is made when the time arrives.
  if (!timeKnown(gps)) {
    pending_ = true;
    beginRaw();
    return;
  }
  open(gps, millis());
}

// Seconds since 1970 of a sample: its own time, or worked out from the vario's clock against the time known at open().
static uint32_t sampleEpoch(uint32_t epoch, uint32_t ms, uint32_t baseEpoch, uint32_t baseMs) {
  if (epoch) return epoch;
  const int32_t dms = (int32_t)(ms - baseMs);
  const int32_t ds = dms >= 0 ? (dms + 500) / 1000 : -((-dms + 500) / 1000);
  return baseEpoch + ds;
}

void IgcLogger::open(const GpsData& gps, uint32_t nowMs) {
  pending_ = false;
  LittleFS.mkdir(kDir);
  baseEpoch_ = epochOf(gps);
  baseMs_ = nowMs;
  // The samples to write first: those kept in the temporary file, or the history in the ring buffer.
  File rawIn;
  if (rawOn_) {
    raw_.close();
    rawOn_ = false;
    rawIn = LittleFS.open(kRawPath, "r");
  }
  // The log is named after the time of its first sample, which may be well before now.
  uint32_t firstEpoch = baseEpoch_;
  Sample s0;
  if (rawIn && rawIn.read((uint8_t*)&s0, sizeof(s0)) == sizeof(s0)) {
    firstEpoch = sampleEpoch(s0.epoch, s0.ms, baseEpoch_, baseMs_);
    rawIn.seek(0);
  } else if (!rawIn && preCount_ > 0) {
    const Sample& p0 = pre_[preHead_];
    firstEpoch = sampleEpoch(p0.epoch, p0.ms, baseEpoch_, baseMs_);
  }
  struct tm fu;
  {
    const time_t ft = (time_t)firstEpoch;
    gmtime_r(&ft, &fu);
  }
  snprintf(id_, sizeof(id_), "%02d%02d%02d-%02d%02d%02d", (fu.tm_year + 1900) % 100, fu.tm_mon + 1, fu.tm_mday, fu.tm_hour, fu.tm_min,
           fu.tm_sec);
  logstore::makeRoom(gMinFree, id_, "");
  // The header goes in a file of its own (<id>.hdr), the fixes in stretches after it (<id>.s000, .s001 ...): see LogStore.h
  {
    File h = LittleFS.open(String(kDir) + "/" + id_ + ".hdr", "w");
    if (!h) {
      LOGE("IGC", "Cannot create the log %s", id_);
      return;
    }
    h.print("AXPVParaVario\r\n");
    h.printf("HFDTEDATE:%02d%02d%02d,01\r\n", fu.tm_mday, fu.tm_mon + 1, (fu.tm_year + 1900) % 100);
    h.printf("HFPLTPILOTINCHARGE:%s\r\n", g_cfg.pilotName);
    h.printf("HFGTYGLIDERTYPE:%s\r\n", g_cfg.gliderType);
    h.print("HFDTMGPSDATUM:WGS84\r\n");
    h.print("HFFTYFRTYPE:ParaVario,XIAO ESP32C3\r\n");
    h.print("HFGPSRECEIVER:u-blox,M10\r\n");
    h.print("HFPRSPRESSALTSENSOR:Infineon,DPS310\r\n");
    h.print("I033639RPM4042VVL4345SVL\r\n");
    h.printf("LXPVVOL,%d,%d,%d,%d,%d\r\n", (int)lroundf(g_cfg.noiseQuietDb), (int)lroundf(g_cfg.noiseLoudDb), g_cfg.autoVolume ? 1 : 0,
             (int)g_cfg.volumeRampPctS, (int)g_cfg.volumeMaxPct);
    const NavState& n = app.nav;
    h.printf("LXPVGND,%d\r\n", (int)lroundf(n.altMslM - n.aglM));
    if (n.lzValid) h.printf("LXPVLZ,%.6f,%.6f,%d\r\n", n.lzLat, n.lzLon, (int)lroundf(n.lzElevM));
    else h.print("LXPVLZ,none\r\n");
    h.close();
  }
  seg_ = 0;
  openSegment();
  if (!file_) return;
  // lastRecordMs_ is kept: the 1 Hz rhythm carries on from the buffered fixes, so the first live
  // record cannot share a second with the last buffered one.
  lastFlushMs_ = 0;
  // The history leading up to takeoff, oldest first.
  int n = 0;
  if (rawIn) {  // the flight so far was kept as it was: the history first, then the marker, then the flight
    Sample s;
    int i = 0;
    bool marked = false;
    while (rawIn.read((uint8_t*)&s, sizeof(s)) == sizeof(s)) {
      if (i == rawPre_) {
        file_.print("LXPVSTART\r\n");
        marked = true;
      }
      writeSample(s);
      ++i;
    }
    if (!marked) file_.print("LXPVSTART\r\n");
    rawIn.close();
    LittleFS.remove(kRawPath);
    n = min(i, rawPre_);
    preCount_ = preHead_ = 0;
  } else {
    n = preCount_;
    for (int i = 0; i < n; ++i) writeSample(pre_[(preHead_ + i) % kMaxPreSamples]);
    preCount_ = preHead_ = 0;
    file_.print("LXPVSTART\r\n");  // the pre-takeoff history ends here: this is takeoff
  }
  lastSlowMs_ = 0;
  lastSpaceCheckMs_ = millis();
  LOGI("IGC", "Logging to %s (%d s of pre-takeoff history)", id_, n);
}

// Opens the next stretch of the flight: <id>.s000, .s001 ...
void IgcLogger::openSegment() {
  snprintf(activePiece_, sizeof(activePiece_), "%s.s%03d", id_, seg_);
  file_ = LittleFS.open(String(kDir) + "/" + activePiece_, "w");
  if (!file_) LOGE("IGC", "Cannot create %s", activePiece_);
}

void IgcLogger::rollSegment() {
  file_.close();
  ++seg_;
  openSegment();
}

// A flight with no time yet: its samples go into a temporary file as they are (the history before takeoff first).
void IgcLogger::beginRaw() {
  rawOn_ = false;
  rawBytes_ = 0;
  rawPre_ = preCount_;
  raw_ = LittleFS.open(kRawPath, "w");
  if (!raw_) {
    LOGW("IGC", "Cannot keep the flight until the time is known");
    return;
  }
  rawOn_ = true;
  for (int i = 0; i < preCount_; ++i) appendRaw(pre_[(preHead_ + i) % kMaxPreSamples]);
  preCount_ = preHead_ = 0;
  LOGI("IGC", "Takeoff before the time is known: keeping the flight until it is");
}

void IgcLogger::appendRaw(const Sample& s) {
  if (!rawOn_ || rawBytes_ + sizeof(s) > kRawMaxBytes) return;
  rawBytes_ += raw_.write((const uint8_t*)&s, sizeof(s));
}

void IgcLogger::writeSample(const Sample& s) {
  struct tm u;
  {
    const time_t t = (time_t)sampleEpoch(s.epoch, s.ms, baseEpoch_, baseMs_);
    gmtime_r(&t, &u);
  }
  int32_t alat = abs(s.latMin), alon = abs(s.lonMin);
  file_.printf("B%02u%02u%02u%02d%05d%c%03d%05d%c%c%05d%05d%04u%03u%03u\r\n", (unsigned)u.tm_hour, (unsigned)u.tm_min, (unsigned)u.tm_sec, (int)(alat / 60000),
               (int)(alat % 60000), s.latMin < 0 ? 'S' : 'N', (int)(alon / 60000), (int)(alon % 60000),
               s.lonMin < 0 ? 'W' : 'E', s.valid ? 'A' : 'V', (int)s.altStd, (int)s.altGps, (unsigned)s.rpm, (unsigned)s.vVol, (unsigned)s.sVol);
}

// The slow values, every 5 s: flags (1 flying, 2 muted, 4 GPS good, 8 barometer ok, 16 microphone, 32 automatic volume), wind from
// (degrees) and speed (0.1 m/s) or -1, -1; battery (0.01 V, percent, minutes left or -1); satellites; HDOP x 10; background noise
// (dB below full scale); the speech and vario volume settings (percent), which the applied volumes in the B records rise from.
void IgcLogger::writeSlow(const NavState& nav) {
  const bool wind = app.wind.valid();
  const int flags = (nav.flying ? 1 : 0) | (app.varioMuted ? 2 : 0) | (nav.gpsGood ? 4 : 0) | (nav.baroOk ? 8 : 0) |
                    (hw::hasMic() ? 16 : 0) | (g_cfg.autoVolume ? 32 : 0);
  const float noise = hw::hasMic() ? mic::noiseDb() : NAN;
  file_.printf("LXPVD,%d,%d,%d,%d,%d,%d,%u,%d,%d,%d,%d\r\n", flags, wind ? (int)lroundf(app.wind.fromDeg()) : -1,
               wind ? (int)lroundf(app.wind.speedMs() * 10.0f) : -1, (int)lroundf(app.battery.volts() * 100.0f),
               (int)app.battery.percent(), (int)app.battery.minutesLeftOrUnknown(), (unsigned)nav.sats,
               (int)lroundf(constrain(nav.hdop, 0.0f, 99.0f) * 10.0f), isfinite(noise) ? (int)lroundf(-noise) : 0,
               (int)g_cfg.speechVolume, (int)volume::varioSetPct());
}

// Keeps only the newest igcPreS samples; the buffer lives in RAM and is never written to flash.
void IgcLogger::pushPre(const Sample& s) {
  int cap = constrain((int)g_cfg.igcPreS, 0, kMaxPreSamples);
  if (cap == 0) {
    preCount_ = preHead_ = 0;
    return;
  }
  while (preCount_ >= cap) {
    preHead_ = (preHead_ + 1) % kMaxPreSamples;
    --preCount_;
  }
  pre_[(preHead_ + preCount_) % kMaxPreSamples] = s;
  ++preCount_;
}

void IgcLogger::update(const NavState& nav, const GpsData& gps) {
  if (!file_ && !rawOn_ && !g_cfg.igcEnabled) return;
  if (nav.ms - lastRecordMs_ < 1000) return;
  lastRecordMs_ = nav.ms;
  if (nav.fix) {
    lastLat_ = nav.lat;
    lastLon_ = nav.lon;
  } else if (lastLat_ == 0 && lastLon_ == 0) {
    // No position yet: the flight is still recorded (as no-GPS records, V) at the start position, so that a late first fix does not
    // cost the start of the flight.
    if (g_cfg.startLat == 0 && g_cfg.startLon == 0) return;
    lastLat_ = g_cfg.startLat;
    lastLon_ = g_cfg.startLon;
  }
  auto metres = [](float m) { return isfinite(m) ? (int32_t)constrain(lroundf(m), -9999L, 99999L) : 0; };
  Sample s;
  s.epoch = timeKnown(gps) ? epochOf(gps) : 0;
  s.ms = nav.ms;
  s.sats = nav.sats;
  {
    const float r = hw::hasMic() ? mic::rpm() : 0.0f;
    s.rpm = (uint16_t)constrain(isfinite(r) ? lroundf(r) : 0L, 0L, 9999L);
  }
  s.vVol = min<uint8_t>(100, volume::varioPct());
  s.sVol = min<uint8_t>(100, volume::speechPct());
  s.valid = nav.fix;
  s.latMin = (int32_t)lround(lastLat_ * 60000.0);
  s.lonMin = (int32_t)lround(lastLon_ * 60000.0);
  // Viewers reject the negative values a true 1013.25 hPa altitude gives on a high-pressure day,
  // so by default log the baro altitude referenced to GPS (QNH-style), never below zero.
  s.altStd = g_cfg.igcQnhAlt ? max<int32_t>(0, metres(nav.altMslM)) : metres(nav.altStdM);
  s.altGps = metres(nav.gpsAltM);
  if (!file_ && pending_ && timeKnown(gps)) open(gps, nav.ms);  // a flight that began before there was a time: written now
  if (!file_) {
    if (pending_) appendRaw(s);
    else pushPre(s);
    char drop[64];
    while (audio::takeSaid(drop, sizeof(drop))) {}  // not recording: nothing to note
    return;
  }
  writeSample(s);
  {  // each spoken call since the last record: LXPVSAY,<priority 0 low .. 3 urgent>,<clips joined with +>
    char line[64];
    while (audio::takeSaid(line, sizeof(line))) file_.printf("LXPVSAY,%s\r\n", line);
  }
  if (!lastSlowMs_ || nav.ms - lastSlowMs_ >= 5000) {
    lastSlowMs_ = nav.ms;
    writeSlow(nav);
  }
  if (file_.size() >= gSegBytes) {  // a stretch is full: the next one
    rollSegment();
    if (!file_) return;
  }
  if (nav.ms - lastSpaceCheckMs_ >= 30000) {  // a long flight: room is made before this one runs out of it, by thinning and deleting
    lastSpaceCheckMs_ = nav.ms;  // older logs, and in the end by trimming the start of this flight; it does not stop recording
    if (logstore::freeBytes() < gKeepFree) logstore::makeRoom(gKeepFree, id_, activePiece_);
    if (logstore::freeBytes() < kStopFreeBytes) {
      LOGE("IGC", "No room at all, recording stopped");
      file_.print("LXPVEND\r\n");
      file_.close();
      return;
    }
  }
  if (nav.ms - lastFlushMs_ >= 10000) {
    lastFlushMs_ = nav.ms;
    file_.flush();
  }
}

void IgcLogger::stop() {
  pending_ = false;
  if (rawOn_) {  // landed and the time never came: there is nothing a viewer could read
    raw_.close();
    rawOn_ = false;
    LittleFS.remove(kRawPath);
  }
  if (file_) {
    file_.print("LXPVEND\r\n");
    file_.close();
  }
}
