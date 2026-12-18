#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

// All values are stored in SI units (m, m/s, s); the web UI converts for display.

enum HeightUnit : int32_t { HU_FEET = 0, HU_METRES = 1 };
enum DistUnit : int32_t { DU_METRES = 0, DU_FEET = 1 };
enum SpeedUnit : int32_t { SU_KMH = 0, SU_MPH = 1, SU_KNOTS = 2 };
enum CircuitSide : int32_t { CS_PILOT = 0, CS_LEFT = 1, CS_RIGHT = 2 };
enum LzMode : int32_t { LZ_TAKEOFF = 0, LZ_MANUAL = 1 };
enum GpsModeSetting : int32_t { GPS_AUTO = 0, GPS_ALWAYS = 1, GPS_NOT_FITTED = 2 };
enum MicModeSetting : int32_t { MIC_AUTO = 0, MIC_ALWAYS = 1, MIC_NOT_FITTED = 2 };

struct Settings {
  int32_t heightUnit = HU_FEET;
  int32_t distUnit = DU_METRES;
  int32_t speedUnit = SU_KMH;
  int32_t theme = 0;  // web page appearance: 0 Auto (follows the phone), 1 Light, 2 Dark

  int32_t micMode = MIC_AUTO;  // whether a microphone is fitted: found by a test of the pin at start-up
  int32_t speechVolume = 15;    // the "Volume" (the key keeps its old name, so stored values carry over): speech, and the base of the vario tone
  int32_t volumeMaxPct = 50;    // background noise raises the volumes towards this, not to 100 %
  int32_t varioVolumePct = 67;  // the vario tone as a percentage of the Volume, 0..120 (before: a volume of its own)
  int32_t volumeRampPctS = 40;  // fastest change of the applied volume, % per second
  bool autoVolume = true;
  float noiseQuietDb = -52.0f;  // dBFS at the mic: at or below this the set volumes are used
  float noiseLoudDb = -30.0f;   // at or above this both volumes go to 100 %
  int32_t noiseReleaseS = 1;

  float rpmPulsesPerRev = 1.0f;  // single-cylinder two-stroke fires once per revolution
  int32_t rpmMin = 1200;
  int32_t rpmMax = 10000;
  float rpmMinConfidence = 3.0f;
  bool showEngTiles = false;  // show the Background noise tile and the RPM confidence on the flight tab (tuning data)
  bool spectrumEnabled = false;  // show the Spectrum tab (needs a build with the spectrum feature)

  bool muteUntilFlight = true;  // no vario beeps until the takeoff has been detected (and again after landing)
  bool varioClimbBeeps = true;
  bool varioSinkAlarm = true;
  float climbThreshold = 0.3f;
  float sinkThreshold = -2.0f;
  float varioBaseHz = 700.0f;
  float varioHzPerMs = 100.0f;
  float varioAccelNoise = 1.0f;
  int32_t baroStuckS = 5;    // an identical barometer reading for this long means a frozen sensor (0 = not checked)
  int32_t varioSettleS = 5;  // vario held at 0 after power-on until this long without movement

  // Climbing: 50, 100, 250, 500, 750, 1000 ft.
  char boundariesUp[128] = "15.24,30.48";  // 50, 100 ft
  // Descending (key kept as "boundaries" so values saved before the split carry over).
  char boundaries[128] = "1.52,3.05,4.57,6.10,9.14,12.19,15.24,30.48";  // 5, 10, 15, 20, 30, 40, 50, 100 ft
  float boundaryStepM = 30.48f;  // 100 ft
  float boundaryHystM = 3.0f;
  bool boundaryClimbing = true;
  bool boundaryDescending = true;
  int32_t heightIntervalS = 60;
  int32_t flightTimeIntervalMin = 10;

  float takeoffSpeedMs = 5.0f / 3.6f;
  int32_t takeoffTimeS = 3;
  float takeoffGainM = 3.048f;  // 10 ft
  float baroTakeoffGainM = 6.096f;   // height gain that counts as takeoff with no usable GPS
  float groundHoldVarioMs = 0.5f;   // ground level stops following the baro above this rate
  float landingSpeedMs = 1.4f;
  int32_t landingTimeS = 5;
  int32_t resumeMaxMin = 180;  // a flight is resumed after a restart in the air only within this long (0 = never)
  float landingNoSpeedAglM = 3.048f;  // 10 ft  // "near the ground": below this height above the landing zone (for the landing decision)
  int32_t landingHighMult = 5;       // a still aircraft ABOVE that height needs this many times the landing time (F10)

  int32_t glideShortS = 1;   // glide ratio tile: main value averaged over this many seconds
  int32_t glideLongS = 20;   // ... and the smaller value over this many
  float glideRatio = 6.0f;  // from a measured flight (Ozone Moto): about 6:1 through the air
  float trimAirspeedMs = 38.0f / 3.6f;
  int32_t glideMarginPct = 0;  // planning (approach, emergency range) uses this much less glide than the ratio in use
  bool glideLearn = false;     // use the engine-off glide measured in this flight instead of the setting

  int32_t lzMode = LZ_TAKEOFF;
  double lzLat = 0.0;
  double lzLon = 0.0;
  float lzElevM = 0.0f;

  // Where the vario is usually switched on: told to the GPS as its starting position, which shortens the first fix.
  double startLat = 51.8;  // about 10 km is all the GPS needs, so no more digits
  double startLon = 0.9;

  int32_t circuitSide = CS_PILOT;
  float circuitHeightM = 152.4f;  // 500 ft
  float upwindLegM = 120.0f;
  float crosswindLegM = 120.0f;
  float downwindLegM = 120.0f;
  float finalHeightM = 15.24f;  // 50 ft
  float minFinalM = 100.0f;
  float arrivalRadiusM = 80.0f;
  float turnLeadS = 3.0f;
  bool turnLearn = true;  // landing support learns how fast the pilot turns from the first two turns and calls the later ones to suit
  float offHeadingDeg = 30.0f;
  int32_t guidanceUpdateS = 20;

  int32_t safeAreaRepeatS = 20;   // repeat "outside the safe area" this often while it holds
  int32_t restrictedRepeatS = 10; // repeat a restricted-area warning this often while it holds

  int32_t emergencyUpdateS = 30;
  float onCourseDeg = 15.0f;

  bool windManual = false;
  float windFromDeg = 0.0f;
  float windSpeedMs = 0.0f;
  float windShowMs = 0.4f / 3.6f;  // the page shows the wind direction (and the windsock) only at or above this speed: a calm has none

  int32_t gpsMode = GPS_AUTO;  // how the vario decides whether a GPS module is fitted (see Hardware.h)
  int32_t gpsRateHz = 5;
  // u-blox time-pulse output, which drives the positioning LED on most M10 breakouts.
  bool gpsLed = false;
  int32_t readyMinSats = 6;
  float readyMaxHdop = 2.0f;
  // The direction arrows (compass, landing zone, windsock) appear above one speed and go below a lower one, each held this long,
  // so a GPS standing still (1 to 2 m/s of noise) does not make them flicker.
  float moveShowMs = 2.0f;
  float moveHideMs = 1.0f;
  int32_t moveHoldS = 3;
  int32_t gpsFixHoldS = 10;  // "GPS fix" is announced once the fix has met the ready limits this long without a break

  // The Bluetooth and Wi-Fi names are plain settings, used exactly as stored. Their default is "ParaVario-" and the last two
  // bytes of this unit's MAC address ("ParaVario-A1B2"): it is written into the stored value at the first start and by a
  // factory reset (and in place of an emptied box), so what the page shows is what the phone sees.
  char bleName[24] = "";
  int32_t bleRateHz = 5;
  bool bleGps = true;
  int32_t bleGpsRateHz = 1;
  int32_t bleWatchRateHz = 5;

  char wifiSsid[33] = "";
  char wifiPass[65] = "";
  // The maintenance connection (the vario also joining a workshop or home Wi-Fi so a computer can reach it and update the
  // firmware) is for the maker and testers, not pilots: off unless switched on, and its settings are hidden until then.
  bool maintWifi = false;
  char serverSsid[33] = "";
  char serverPass[65] = "";
  // The key (from openaip.net, free) that lets the maps show airspace. Used by the page on the phone only; the vario never connects to OpenAIP.
  char openaipKey[65] = "";
  // While the vario searches for the server network its own network is unreliable (one radio,
  // channel hopping), so give up after this long without a connection. 0 = keep trying.
  int32_t serverGiveUpS = 5;

  float battDivider = 2.0f;
  float battCal = 0.999f;
  float battLowV = 3.5f;
  float battCriticalV = 3.3f;  // under this: an urgent call every minute
  float battFullV = 3.97f;    // settled voltage of a full battery off the charger: shown as 100%
  float battChargeV = 4.10f;  // at or above this the battery is taken to be on charge
  bool battLearn = true;
  int32_t battRunMin = 265;  // minutes from a full battery to empty, until a discharge has been learned

  int32_t memGuardKb = 12;   // last-resort restart when free memory stays below this (half of it in flight); 0 = never
  int32_t memGuardS = 30;    // ... for this long
  bool igcEnabled = true;
  int32_t igcPreS = 20;
  bool igcQnhAlt = true;
  char assistChipcode[64] = "";  // u-blox AssistNow device code, got by the page through the relay (tools/assistnow-relay)
  char assistToken[48] = "";     // the ZTP token of the Thingstream device profile (used once, to get the chipcode)
  char assistRelay[96] = "";     // address of the relay (a Cloudflare Worker) the page fetches the orbit data through
  int32_t assistDays = 3;        // days of orbits to fetch (the service gives 1, 3, 7 or 14)
  char pilotName[32] = "";
  char gliderType[32] = "Paramotor";
};

extern Settings g_cfg;

namespace settings {
void load();
bool save();
void resetDefaults();
void toJson(JsonObject obj);
// All settings as JSON text in out (the working copy is freed before this returns).
void toJsonString(String& out);
void writeJson(Print& out);  // the same JSON, written field by field: no whole document or copy in memory
// Applies known keys, clamped to their limits. Returns true if a changed key needs a restart.
bool fromJson(JsonObjectConst obj);
// Names this unit advertises: the stored settings, exactly (the default value, made when there is none, has the unit code).
const char* bleName();
const char* apSsid();
// The settings table for the web page, one entry at a time so it can be sent in small pieces.
int schemaCount();
// Fills `o` with the description of setting `index` for the settings page. Returns false (and
// leaves `o` empty) for a setting that does not apply to the hardware fitted.
bool schemaEntry(int index, JsonObject o);
}  // namespace settings
