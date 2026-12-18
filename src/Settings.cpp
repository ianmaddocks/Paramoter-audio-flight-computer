#include "Settings.h"
#include "sensors/Mic.h"

#include "Hardware.h"
#include "Log.h"

#include <Preferences.h>

#include <algorithm>
#include <vector>

Settings g_cfg;

namespace {

enum class FT : uint8_t { Bool, Int, Float, Double, Str, Enum, List };

// unit: how the web UI converts/labels the value ("height", "dist", "speed" are user-unit
// conversions; anything else is a literal suffix).
struct Field {
  const char* key;
  const char* group;
  const char* label;
  FT type;
  const char* unit;
  void* ptr;
  float min;
  float max;
  uint16_t size;
  const char* opts;
  bool restart;
};

#define B(k, g, l) {#k, g, l, FT::Bool, "", &g_cfg.k, 0, 1, 0, nullptr, false}
#define BR(k, g, l) {#k, g, l, FT::Bool, "", &g_cfg.k, 0, 1, 0, nullptr, true}
#define I(k, g, l, u, mn, mx) {#k, g, l, FT::Int, u, &g_cfg.k, mn, mx, 0, nullptr, false}
#define IR(k, g, l, u, mn, mx) {#k, g, l, FT::Int, u, &g_cfg.k, mn, mx, 0, nullptr, true}
#define FL(k, g, l, u, mn, mx) {#k, g, l, FT::Float, u, &g_cfg.k, mn, mx, 0, nullptr, false}
#define D(k, g, l, mn, mx) {#k, g, l, FT::Double, "", &g_cfg.k, mn, mx, 0, nullptr, false}
#define S(k, g, l) {#k, g, l, FT::Str, "", &g_cfg.k, 0, 0, sizeof(g_cfg.k), nullptr, false}
#define SR(k, g, l) {#k, g, l, FT::Str, "", &g_cfg.k, 0, 0, sizeof(g_cfg.k), nullptr, true}
#define E(k, g, l, o) {#k, g, l, FT::Enum, "", &g_cfg.k, 0, 0, 0, o, false}
#define ER(k, g, l, o) {#k, g, l, FT::Enum, "", &g_cfg.k, 0, 0, 0, o, true}

const Field kFields[] = {
    E(heightUnit, "Units", "Height", "Feet|Metres"),
    E(distUnit, "Units", "Distance", "Metres / km|Feet / miles"),
    E(speedUnit, "Units", "Speed", "km/h|mph|knots"),
    E(theme, "Units", "Appearance", "Auto|Light|Dark"),

    I(speechVolume, "Audio", "Volume", "%", 0, 100),
    I(varioVolumePct, "Audio", "Vario volume (% of Volume)", "%", 0, 120),
    I(volumeMaxPct, "Audio", "Highest volume with background noise", "%", 10, 100),
    I(volumeRampPctS, "Audio", "Fastest volume change (lower = gentler)", "%/s", 5, 500),
    ER(micMode, "Audio", "Microphone", "Auto-detect|Always present|Not fitted"),
    B(autoVolume, "Audio", "Raise volume with background noise"),
    FL(noiseQuietDb, "Audio", "Noise for set volume (see Background noise tile)", "dBFS", -90.0f, 0.0f),
    FL(noiseLoudDb, "Audio", "Noise for full volume", "dBFS", -90.0f, 0.0f),
    I(noiseReleaseS, "Audio", "Volume fall time after noise drops", "s", 1, 60),

    FL(rpmPulsesPerRev, "Engine RPM", "Sound pulses per revolution (2-stroke = 1, 4-stroke = 0.5)", "", 0.25f, 8.0f),
    I(rpmMin, "Engine RPM", "Lowest RPM", "rpm", 300, 20000),
    I(rpmMax, "Engine RPM", "Highest RPM", "rpm", 1000, 30000),
    FL(rpmMinConfidence, "Engine RPM", "Minimum confidence (see Mic tile)", "", 1.0f, 20.0f),
    B(showEngTiles, "Engine RPM", "Show background noise and RPM confidence on the flight tab"),
    B(spectrumEnabled, "Engine RPM", "Show the Spectrum tab"),

    B(muteUntilFlight, "Vario", "Mute until flight"),
    B(varioClimbBeeps, "Vario", "Climb beeps"),
    B(varioSinkAlarm, "Vario", "Sink beeps"),
    FL(climbThreshold, "Vario", "Climb threshold", "m/s", 0.0f, 5.0f),
    FL(sinkThreshold, "Vario", "Sink threshold", "m/s", -10.0f, 0.0f),
    FL(varioBaseHz, "Vario tuning", "Base tone", "Hz", 200.0f, 2000.0f),
    FL(varioHzPerMs, "Vario tuning", "Tone rise per m/s", "Hz", 0.0f, 400.0f),
    FL(varioAccelNoise, "Vario tuning", "Responsiveness (higher = faster, noisier)", "", 0.05f, 10.0f),
    I(varioSettleS, "Vario tuning", "Settle time at power-on", "s", 0, 30),
    I(baroStuckS, "Vario tuning", "Barometer frozen after (0 = not checked)", "s", 0, 60),

    // Each "Announce" switch sits above its list; the web page greys the list out while it is off
    // (gate table in WebPage.h).
    B(boundaryClimbing, "Height calls", "Announce when climbing"),
    {"boundariesUp", "Height calls", "Boundaries when climbing", FT::List, "height", &g_cfg.boundariesUp, 0, 0,
     sizeof(g_cfg.boundariesUp), nullptr, false},
    B(boundaryDescending, "Height calls", "Announce when descending"),
    {"boundaries", "Height calls", "Boundaries when descending", FT::List, "height", &g_cfg.boundaries, 0, 0,
     sizeof(g_cfg.boundaries), nullptr, false},
    FL(boundaryStepM, "Height calls", "Repeat every (above last boundary)", "height", 0.0f, 2000.0f),
    FL(boundaryHystM, "Height calls", "Hysteresis", "height", 0.0f, 50.0f),
    I(heightIntervalS, "Height calls", "Periodic height every (0 = off)", "s", 0, 3600),
    I(flightTimeIntervalMin, "Height calls", "Flight time every (0 = off)", "min", 0, 120),

    FL(takeoffSpeedMs, "Takeoff & landing", "Takeoff ground speed", "speed", 1.0f, 30.0f),
    I(takeoffTimeS, "Takeoff & landing", "Takeoff speed held for", "s", 1, 60),
    FL(takeoffGainM, "Takeoff & landing", "Takeoff height gain", "height", 1.0f, 100.0f),
    FL(baroTakeoffGainM, "Takeoff & landing", "Takeoff height gain without GPS", "height", 3.0f, 200.0f),
    FL(groundHoldVarioMs, "Takeoff & landing", "Ground level held when climbing or sinking faster than", "m/s",
       0.1f, 3.0f),
    FL(landingSpeedMs, "Takeoff & landing", "Landed by ground speed", "speed", 0.2f, 10.0f),
    I(landingTimeS, "Takeoff & landing", "Landed after", "s", 5, 300),
    FL(landingNoSpeedAglM, "Takeoff & landing", "Counts as near the ground below", "height", 3.0f, 100.0f),
    I(landingHighMult, "Takeoff & landing", "Landed above that height: wait this many times longer", "x", 1, 20),
    I(resumeMaxMin, "GPS", "Resume the flight if switched back on within (0 = never)", "min", 0, 720),

    I(glideShortS, "Glide", "Glide ratio tile: average over", "s", 1, 10),
    I(glideLongS, "Glide", "Glide ratio tile: second average over", "s", 10, 120),
    FL(glideRatio, "Glide", "Glide ratio (engine off)", ":1", 2.0f, 12.0f),
    FL(trimAirspeedMs, "Glide", "Trim airspeed (engine off)", "speed", 5.0f, 25.0f),
    I(glideMarginPct, "Glide", "Glide safety margin (landing and emergency)", "%", 0, 40),
    B(glideLearn, "Glide", "Use the glide measured in flight (engine off)"),

    E(lzMode, "Landing zone", "Landing zone", "Takeoff point|Manual"),
    D(lzLat, "Landing zone", "Latitude", -90.0f, 90.0f),
    D(lzLon, "Landing zone", "Longitude", -180.0f, 180.0f),
    FL(lzElevM, "Landing zone", "Elevation (MSL)", "height", -500.0f, 6000.0f),
    D(startLat, "GPS start", "Start latitude (helps the GPS find its position)", -90.0f, 90.0f),
    D(startLon, "GPS start", "Start longitude (helps the GPS find its position)", -180.0f, 180.0f),

    E(circuitSide, "Landing approach", "Circuit direction", "Pilot's choice|Left hand|Right hand"),
    FL(circuitHeightM, "Landing approach", "Circuit height", "height", 30.0f, 500.0f),
    FL(upwindLegM, "Landing approach", "Upwind leg", "dist", 50.0f, 2000.0f),
    FL(crosswindLegM, "Landing approach", "Crosswind leg", "dist", 50.0f, 2000.0f),
    FL(downwindLegM, "Landing approach", "Downwind leg (target)", "dist", 50.0f, 2000.0f),
    FL(finalHeightM, "Landing approach", "Start final at", "height", 10.0f, 200.0f),
    FL(minFinalM, "Landing approach", "Minimum final length", "dist", 30.0f, 1000.0f),
    FL(arrivalRadiusM, "Landing approach", "Circuit start capture radius", "dist", 20.0f, 500.0f),
    FL(turnLeadS, "Landing approach", "Call turns early by", "s", 0.0f, 15.0f),
    B(turnLearn, "Landing approach", "Learn how fast I turn from the first two turns"),
    FL(offHeadingDeg, "Landing approach", "Off-heading warning", "°", 10.0f, 90.0f),
    I(guidanceUpdateS, "Landing approach", "Guidance update every", "s", 5, 120),

    I(safeAreaRepeatS, "Areas", "Repeat that warning every", "s", 5, 120),
    I(restrictedRepeatS, "Areas", "Repeat a restricted-area warning every", "s", 5, 60),
    S(openaipKey, "Areas", "OpenAIP key (airspace on the maps)"),

    I(emergencyUpdateS, "Emergency", "Distance update every", "s", 5, 300),
    FL(onCourseDeg, "Emergency", "On-course tolerance", "°", 5.0f, 45.0f),

    B(windManual, "Wind", "Use manual wind (overrides estimate)"),
    FL(windFromDeg, "Wind", "Wind from", "°", 0.0f, 359.9f),
    FL(windSpeedMs, "Wind", "Wind speed", "speed", 0.0f, 25.0f),
    FL(windShowMs, "Wind", "Show the wind direction at or above", "speed", 0.0f, 5.0f),

    E(gpsMode, "GPS", "GPS module", "Auto-detect|Always present|Not fitted"),
    IR(gpsRateHz, "GPS", "Update rate", "Hz", 1, 10),
    BR(gpsLed, "GPS", "GPS module LED (time-pulse output)"),
    I(readyMinSats, "GPS", "Ready to fly: minimum satellites", "", 4, 20),
    FL(readyMaxHdop, "GPS", "Ready to fly: maximum HDOP", "", 0.5f, 10.0f),
    FL(moveShowMs, "GPS", "Show the direction arrows above", "speed", 0.5f, 10.0f),
    FL(moveHideMs, "GPS", "Hide the direction arrows below", "speed", 0.2f, 10.0f),
    I(moveHoldS, "GPS", "Arrows: speed must hold for", "s", 0, 30),
    I(gpsFixHoldS, "GPS", "Announce \"GPS fix\" after the fix has held for", "s", 0, 60),

    SR(bleName, "Bluetooth", "Device name (default ParaVario-XXXX, with the unit code)"),
    I(bleRateHz, "Bluetooth", "Vario sentences ($LK8EX1, $LXWP0) rate", "Hz", 1, 10),
    B(bleGps, "Bluetooth", "Send pseudo-GPS ($GPGGA, $GPRMC)"),
    I(bleGpsRateHz, "Bluetooth", "Pseudo-GPS rate", "Hz", 1, 10),
    I(bleWatchRateHz, "Bluetooth", "Watch data rate", "Hz", 1, 10),

    SR(wifiSsid, "Wi-Fi", "Network name"),
    SR(wifiPass, "Wi-Fi", "Password (8+ chars, blank = open)"),
    BR(maintWifi, "Firmware Update", "Enable maintenance server connection"),
    SR(serverSsid, "Firmware Update", "WiFi SSID"),
    SR(serverPass, "Firmware Update", "WiFi password"),
    I(serverGiveUpS, "Firmware Update", "Stop looking after (0=never)", "s", 0, 600),

    FL(battDivider, "Battery", "Divider ratio", "", 1.0f, 10.0f),
    FL(battCal, "Battery", "Calibration factor", "", 0.8f, 1.2f),
    FL(battLowV, "Battery", "Low battery warning", "V", 3.0f, 4.0f),
    FL(battCriticalV, "Battery", "Critical battery warning", "V", 3.0f, 3.9f),
    FL(battFullV, "Battery", "Voltage shown as 100% (off the charger)", "V", 3.85f, 4.25f),
    FL(battChargeV, "Battery", "Shown as charging above", "V", 3.95f, 4.30f),
    B(battLearn, "Battery", "Estimate minutes left, and learn from each full discharge"),
    I(battRunMin, "Battery", "Runtime on a full battery, used until learned", "min", 30, 1440),

    B(igcEnabled, "Logging", "Record IGC flight logs"),
    B(igcQnhAlt, "Logging", "IGC pressure altitude referenced to GPS (off = true 1013 hPa, can be negative)"),
    I(igcPreS, "Logging", "Keep this much track before takeoff (RAM only, 0 = off)", "s", 0, 120),
    I(memGuardKb, "Logging", "Restart (keeping the flight) if free memory stays below (0 = never)", "kB", 0, 64),
    I(memGuardS, "Logging", "... for this long", "s", 10, 300),
    S(assistRelay, "GPS start", "u-blox AssistNow relay address"),
    S(assistToken, "GPS start", "u-blox AssistNow token (from your Thingstream device profile)"),
    S(assistChipcode, "GPS start", "u-blox AssistNow chipcode (filled in by the page)"),
    I(assistDays, "GPS start", "Days of satellite orbits to fetch", "days", 1, 14),
    S(pilotName, "Logging", "Pilot name"),
    S(gliderType, "Logging", "Wing / motor"),
};

#undef B
#undef I
#undef IR
#undef FL
#undef D
#undef S
#undef SR
#undef E
#undef ER

// Settings for hardware this vario does not have are left out of the settings page (they keep
// their stored values, and nothing reads them).
bool listed(const char* const* list, size_t n, const char* name) {
  for (size_t i = 0; i < n; ++i) {
    if (strcmp(list[i], name) == 0) return true;
  }
  return false;
}

bool available(const Field& f) {
  if (strcmp(f.key, "gpsMode") == 0) return true;  // the one GPS setting to show even with no GPS
  static const char* const kGpsGroups[] = {"Glide", "Landing zone", "Landing approach", "Areas", "Emergency",
                                           "Wind",  "GPS",          "Logging"};
  static const char* const kGpsKeys[] = {"distUnit",       "speedUnit", "takeoffSpeedMs", "takeoffTimeS",
                                         "takeoffGainM",   "landingSpeedMs", "bleGps",    "bleGpsRateHz"};
  static const char* const kMicGroups[] = {"Engine RPM"};
  static const char* const kMicKeys[] = {"autoVolume", "noiseQuietDb", "noiseLoudDb", "noiseReleaseS"};
  if (!hw::hasGps() && (listed(kGpsGroups, sizeof(kGpsGroups) / sizeof(kGpsGroups[0]), f.group) ||
                        listed(kGpsKeys, sizeof(kGpsKeys) / sizeof(kGpsKeys[0]), f.key))) {
    return false;
  }
  if (!hw::hasMic() && (listed(kMicGroups, sizeof(kMicGroups) / sizeof(kMicGroups[0]), f.group) ||
                        listed(kMicKeys, sizeof(kMicKeys) / sizeof(kMicKeys[0]), f.key))) {
    return false;
  }
  return true;
}

int enumCount(const char* opts) {
  int n = 1;
  for (const char* p = opts; *p; ++p) n += (*p == '|');
  return n;
}

// Parses a comma list, drops invalid entries, sorts ascending, rewrites in place.
void normaliseList(char* buf, size_t size) {
  std::vector<float> v;
  const char* p = buf;
  while (*p) {
    char* end;
    float f = strtof(p, &end);
    if (end == p) {
      ++p;
      continue;
    }
    if (f > 0.0f && f < 10000.0f) v.push_back(f);
    p = end;
  }
  std::sort(v.begin(), v.end());
  v.erase(std::unique(v.begin(), v.end()), v.end());
  String out;
  for (size_t i = 0; i < v.size(); ++i) {
    char tmp[16];
    snprintf(tmp, sizeof(tmp), "%s%.2f", i ? "," : "", v[i]);
    if (out.length() + strlen(tmp) >= size) break;
    out += tmp;
  }
  strlcpy(buf, out.c_str(), size);
}

}  // namespace

namespace hw {
#if !PV_TEST
bool hasMic() { return PV_HAS_MIC && mic::fitted(); }
#endif
bool hasSpectrum() { return PV_HAS_SPECTRUM && g_cfg.spectrumEnabled && hasMic(); }
}  // namespace hw

namespace settings {

void toJson(JsonObject obj) {
  for (const Field& f : kFields) {
    switch (f.type) {
      case FT::Bool: obj[f.key] = *static_cast<bool*>(f.ptr); break;
      case FT::Int:
      case FT::Enum: obj[f.key] = *static_cast<int32_t*>(f.ptr); break;
      case FT::Float: obj[f.key] = *static_cast<float*>(f.ptr); break;
      case FT::Double: obj[f.key] = *static_cast<double*>(f.ptr); break;
      case FT::Str:
      case FT::List: obj[f.key] = static_cast<const char*>(f.ptr); break;
    }
  }
}

bool fromJson(JsonObjectConst obj) {
  bool restart = false;
  for (const Field& f : kFields) {
    JsonVariantConst v = obj[f.key];
    if (v.isNull()) continue;
    bool changed = false;
    switch (f.type) {
      case FT::Bool: {
        bool* p = static_cast<bool*>(f.ptr);
        bool nv = v.as<bool>();
        changed = nv != *p;
        *p = nv;
        break;
      }
      case FT::Int:
      case FT::Enum: {
        int32_t* p = static_cast<int32_t*>(f.ptr);
        int32_t nv = v.as<int32_t>();
        int32_t lo = f.type == FT::Enum ? 0 : (int32_t)f.min;
        int32_t hi = f.type == FT::Enum ? enumCount(f.opts) - 1 : (int32_t)f.max;
        nv = constrain(nv, lo, hi);
        changed = nv != *p;
        *p = nv;
        break;
      }
      case FT::Float: {
        float* p = static_cast<float*>(f.ptr);
        float nv = v.as<float>();
        if (isnan(nv)) break;
        nv = constrain(nv, f.min, f.max);
        changed = nv != *p;
        *p = nv;
        break;
      }
      case FT::Double: {
        double* p = static_cast<double*>(f.ptr);
        double nv = v.as<double>();
        if (isnan(nv)) break;
        nv = constrain(nv, (double)f.min, (double)f.max);
        changed = nv != *p;
        *p = nv;
        break;
      }
      case FT::Str:
      case FT::List: {
        char* p = static_cast<char*>(f.ptr);
        const char* nv = v.as<const char*>();
        if (!nv) break;
        char tmp[128];
        strlcpy(tmp, nv, std::min<size_t>(sizeof(tmp), f.size));
        if (f.type == FT::List) normaliseList(tmp, f.size);
        changed = strcmp(tmp, p) != 0;
        strlcpy(p, tmp, f.size);
        break;
      }
    }
    if (changed && f.restart) restart = true;
  }
  return restart;
}

namespace {
constexpr char kDefaultName[] = "ParaVario";

// Last two bytes of the factory MAC address as four hex digits, fixed for the life of the unit.
const char* unitSuffix() {
  static char suffix[5] = "";
  if (!suffix[0]) {
    const uint64_t mac = ESP.getEfuseMac();  // byte 0 of the address in the low bits
    snprintf(suffix, sizeof(suffix), "%02X%02X", (unsigned)((mac >> 32) & 0xFF), (unsigned)((mac >> 40) & 0xFF));
  }
  return suffix;
}

// The default name of this unit: "ParaVario-" and the unit code.
const char* defaultName(char* out, size_t size) {
  snprintf(out, size, "%s-%s", kDefaultName, unitSuffix());
  return out;
}
}  // namespace

// The names are the stored settings, exactly as they are.
const char* bleName() { return g_cfg.bleName; }

const char* apSsid() { return g_cfg.wifiSsid; }

int schemaCount() { return sizeof(kFields) / sizeof(kFields[0]); }

bool schemaEntry(int index, JsonObject o) {
  static const char* kTypeNames[] = {"bool", "int", "float", "double", "str", "enum", "list"};
  const Field& f = kFields[index];
  if (!available(f)) return false;
  {
    o["k"] = f.key;
    o["g"] = f.group;
    o["l"] = f.label;
    o["t"] = kTypeNames[(int)f.type];
    if (f.unit && *f.unit) o["u"] = f.unit;
    if (f.type == FT::Int || f.type == FT::Float || f.type == FT::Double) {
      o["min"] = f.min;
      o["max"] = f.max;
    }
    if (f.opts) o["o"] = f.opts;
    if (f.size) o["n"] = f.size - 1;
    if (f.restart) o["r"] = true;
  }
  return true;
}

static void loadStored() {
  Preferences prefs;
  // Read-write open creates the namespace on a fresh device instead of logging NOT_FOUND.
  if (!prefs.begin("paravario", false)) return;
  String s = prefs.isKey("cfg") ? prefs.getString("cfg", "") : String();
  prefs.end();
  if (s.isEmpty()) return;
  JsonDocument doc;
  if (deserializeJson(doc, s) != DeserializationError::Ok) {
    LOGW("CFG", "Stored settings unreadable, using defaults");
    return;
  }
  JsonObject root = doc.as<JsonObject>();
  if (root["serverSsid"].isNull() && !root["homeSsid"].isNull()) {
    root["serverSsid"] = root["homeSsid"];
  }
  // The vario volume was a volume of its own: now a percentage of the Volume (the old speech volume).
  if (root["varioVolumePct"].isNull() && root["varioVolume"].is<int>()) {
    const int base = root["speechVolume"] | 15;
    const int old = root["varioVolume"];
    root["varioVolumePct"] = base > 0 ? constrain((old * 100 + base / 2) / base, 0, 120) : 100;
  }
  // The old "Vario beeps enabled" master switch is gone: where it was off, switch off both beeps instead.
  if (root["varioEnabled"].is<bool>() && !root["varioEnabled"].as<bool>()) {
    root["varioClimbBeeps"] = false;
    root["varioSinkAlarm"] = false;
  }
  if (root["serverPass"].isNull() && !root["homePass"].isNull()) {
    root["serverPass"] = root["homePass"];
  }
  // Units that already had a server network set keep using it: the switch is new.
  if (root["maintWifi"].isNull() && root["serverSsid"].is<const char*>() && root["serverSsid"].as<const char*>()[0]) {
    root["maintWifi"] = true;
  }
  fromJson(doc.as<JsonObjectConst>());
}

// The settings as a JSON object, one field at a time (each value through ArduinoJson, so the text is the same as from toJson). The
// whole table as a document needs several kB of memory at once, and the text of it as much again.
void writeJson(Print& out) {
  out.write('{');
  bool first = true;
  for (const Field& f : kFields) {
    if (!first) out.write(',');
    first = false;
    out.write('"');
    out.print(f.key);
    out.print("\":");
    JsonDocument d;
    switch (f.type) {
      case FT::Bool: d.set(*static_cast<bool*>(f.ptr)); break;
      case FT::Int:
      case FT::Enum: d.set(*static_cast<int32_t*>(f.ptr)); break;
      case FT::Float: d.set(*static_cast<float*>(f.ptr)); break;
      case FT::Double: d.set(*static_cast<double*>(f.ptr)); break;
      case FT::Str:
      case FT::List: d.set(static_cast<const char*>(f.ptr)); break;
    }
    String t;  // (through a String: the build has that serializer already, a second one for Print costs about 5 kB of flash)
    serializeJson(d, t);
    out.print(t);
  }
  out.write('}');
}

namespace {
struct CountOut : Print {
  size_t n = 0;
  size_t write(uint8_t) override { return ++n, 1; }
  size_t write(const uint8_t*, size_t len) override { return n += len, len; }
};
struct StringOut : Print {
  String& s;
  explicit StringOut(String& str) : s(str) {}
  size_t write(uint8_t c) override { return s.concat((char)c) ? 1 : 0; }
  size_t write(const uint8_t* b, size_t len) override { return s.concat((const char*)b, len) ? len : 0; }
};
}  // namespace

void toJsonString(String& out) {
  CountOut c;
  writeJson(c);
  out = "";
  out.reserve(c.n + 1);  // one allocation of the right size
  StringOut so(out);
  writeJson(so);
}

bool save() {
  String s;
  toJsonString(s);
  Preferences prefs;
  if (!prefs.begin("paravario", false)) return false;
  bool ok = prefs.putString("cfg", s) == s.length();
  prefs.end();
  return ok;
}

// The default Wi-Fi and Bluetooth names include the unit code ("ParaVario-12B8"). They are written into the settings, visibly,
// wherever a name is empty: a fresh unit, a factory reset, or a box the owner emptied (an empty name cannot be used).
// A name that is there is never changed.
static void applyUnitNames() {
  char tmp[33];
  bool changed = false;
  if (!g_cfg.bleName[0]) {
    strlcpy(g_cfg.bleName, defaultName(tmp, sizeof(tmp)), sizeof(g_cfg.bleName));
    changed = true;
  }
  if (!g_cfg.wifiSsid[0]) {
    strlcpy(g_cfg.wifiSsid, defaultName(tmp, sizeof(tmp)), sizeof(g_cfg.wifiSsid));
    changed = true;
  }
  if (changed) save();
}

void load() {
  loadStored();
  applyUnitNames();
}

void resetDefaults() {
  g_cfg = Settings();
  applyUnitNames();
  save();
}

}  // namespace settings
