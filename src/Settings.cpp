#include "Settings.h"
#include <Preferences.h>
#include "Config.h"
#include "Log.h"

Settings settings;

static const char *NS = "mymount";

// Created by load(), which runs in setup() before any other task is started.
static SemaphoreHandle_t mutex = nullptr;

SettingsLock::SettingsLock() {
  if (mutex) xSemaphoreTakeRecursive(mutex, portMAX_DELAY);
}

SettingsLock::~SettingsLock() {
  if (mutex) xSemaphoreGiveRecursive(mutex);
}

static const AxisSettings AXIS_DEFAULTS[2] = {
    {RA_MICROSTEPS, RA_GEAR_RATIO, RA_INVERT_DIR, RA_RUN_CURRENT_MA, RA_HOME_SEARCH_DIR, RA_HOME_SWITCH_ANGLE,
     RA_HOME_ON_MV, RA_HOME_OFF_MV},
    {DEC_MICROSTEPS, DEC_GEAR_RATIO, DEC_INVERT_DIR, DEC_RUN_CURRENT_MA, DEC_HOME_SEARCH_DIR, DEC_HOME_SWITCH_ANGLE,
     DEC_HOME_ON_MV, DEC_HOME_OFF_MV},
};
static const char *AXIS_PREFIX[2] = {"ra", "dec"};

double Settings::stepsPerDeg(int axisIndex, const AxisSettings &a) {
  double stepAngle = axisIndex == 0 ? RA_MOTOR_STEP_ANGLE : DEC_MOTOR_STEP_ANGLE;
  return (360.0 / stepAngle) * a.microsteps * a.gearRatio / 360.0;
}

static bool validMicrosteps(uint16_t m) { return m >= 1 && m <= 256 && (m & (m - 1)) == 0; }

// Keeps the home sensor levels in range, with the off level at least HOME_MIN_GAP_MV
// beyond the on level (above it for an active-low sensor, below it for active high).
static void sanitizeHomeLevels(uint16_t &onMv, uint16_t &offMv) {
  int on = onMv, off = offMv;
#if HOME_SWITCH_ACTIVE_LOW
  on = constrain(on, 0, HOME_MAX_MV - HOME_MIN_GAP_MV);
  off = constrain(off, on + HOME_MIN_GAP_MV, HOME_MAX_MV);
#else
  on = constrain(on, HOME_MIN_GAP_MV, HOME_MAX_MV);
  off = constrain(off, 0, on - HOME_MIN_GAP_MV);
#endif
  onMv = (uint16_t)on;
  offMv = (uint16_t)off;
}

void Settings::sanitize() {
  latitude = constrain(latitude, -90.0, 90.0);
  longitude = constrain(longitude, -180.0, 180.0);
  guideRate = constrain(guideRate, 0.1, 1.0);
  slewRate = constrain(slewRate, 0.05, (double)MAX_SLEW_RATE);
  meridianLimit = constrain(meridianLimit, 0.0, 120.0);
  minGotoAlt = constrain(minGotoAlt, -30.0, 90.0);
  maxGotoAlt = constrain(maxGotoAlt, minGotoAlt, 90.0);
  if (!(parkAxis1 >= -180.0 && parkAxis1 <= 180.0)) parkAxis1 = 0;
  if (!(parkAxis2 >= -180.0 && parkAxis2 <= 180.0)) parkAxis2 = 0;
  if (logLevel > (uint8_t)Log::Level::Error) logLevel = (uint8_t)Log::Level::Info;
  if (hostname.length() == 0) hostname = DEFAULT_HOSTNAME;
  for (int i = 0; i < 2; i++) {
    AxisSettings &a = axis[i];
    if (!validMicrosteps(a.microsteps)) a.microsteps = AXIS_DEFAULTS[i].microsteps;
    if (!(a.gearRatio >= MIN_GEAR_RATIO && a.gearRatio <= MAX_GEAR_RATIO)) a.gearRatio = AXIS_DEFAULTS[i].gearRatio;
    a.currentMa = constrain(a.currentMa, (uint16_t)MIN_RUN_CURRENT_MA, (uint16_t)MAX_RUN_CURRENT_MA);
    if (a.homeDir != 1 && a.homeDir != -1) a.homeDir = AXIS_DEFAULTS[i].homeDir;
    if (!(a.homeAngle >= -180.0 && a.homeAngle <= 180.0)) a.homeAngle = AXIS_DEFAULTS[i].homeAngle;
    sanitizeHomeLevels(a.homeOnMv, a.homeOffMv);
  }
}

// NVS keys are limited to 15 characters: "dec.hang" etc. is well within that.
static String key(int i, const char *name) { return String(AXIS_PREFIX[i]) + "." + name; }

void Settings::load() {
  if (!mutex) mutex = xSemaphoreCreateRecursiveMutex();
  SettingsLock lock;
  Preferences p;
  p.begin(NS, true);
  ssid = p.getString("ssid", DEFAULT_WIFI_SSID);
  password = p.getString("pass", DEFAULT_WIFI_PASSWORD);
  hostname = p.getString("host", DEFAULT_HOSTNAME);
  latitude = p.getDouble("lat", DEFAULT_LATITUDE);
  longitude = p.getDouble("lon", DEFAULT_LONGITUDE);
  elevation = p.getDouble("elev", DEFAULT_ELEVATION);
  guideRate = p.getDouble("guide", DEFAULT_GUIDE_RATE);
  slewRate = p.getDouble("slew", DEFAULT_SLEW_RATE);
  // Older firmware stored the limit in degrees under "merid".
  meridianLimit = p.getDouble("meridm", p.getDouble("merid", DEFAULT_MERIDIAN_LIMIT * 0.25) * 4.0);
  minGotoAlt = p.getDouble("minalt", DEFAULT_MIN_GOTO_ALT);
  maxGotoAlt = p.getDouble("maxalt", DEFAULT_MAX_GOTO_ALT);
  parkAxis1 = p.getDouble("park1", 0.0);
  parkAxis2 = p.getDouble("park2", 0.0);
  parked = p.getBool("parked", false);
  logLevel = p.getUChar("loglvl", (uint8_t)Log::Level::Info);
  logLx200 = p.getBool("loglx", false);
  logAlpaca = p.getBool("logalp", false);
  for (int i = 0; i < 2; i++) {
    const AxisSettings &d = AXIS_DEFAULTS[i];
    AxisSettings &a = axis[i];
    a.microsteps = p.getUShort(key(i, "ms").c_str(), d.microsteps);
    a.gearRatio = p.getDouble(key(i, "gear").c_str(), d.gearRatio);
    a.invert = p.getBool(key(i, "inv").c_str(), d.invert);
    a.currentMa = p.getUShort(key(i, "cur").c_str(), d.currentMa);
    a.homeDir = p.getChar(key(i, "hdir").c_str(), d.homeDir);
    a.homeAngle = p.getDouble(key(i, "hang").c_str(), d.homeAngle);
    a.homeOnMv = p.getUShort(key(i, "hon").c_str(), d.homeOnMv);
    a.homeOffMv = p.getUShort(key(i, "hoff").c_str(), d.homeOffMv);
  }
  p.end();
  sanitize();
}

void Settings::save() {
  SettingsLock lock;
  sanitize();
  Preferences p;
  p.begin(NS, false);
  p.putString("ssid", ssid);
  p.putString("pass", password);
  p.putString("host", hostname);
  p.putDouble("lat", latitude);
  p.putDouble("lon", longitude);
  p.putDouble("elev", elevation);
  p.putDouble("guide", guideRate);
  p.putDouble("slew", slewRate);
  p.putDouble("meridm", meridianLimit);
  if (p.isKey("merid")) p.remove("merid");
  p.putDouble("minalt", minGotoAlt);
  p.putDouble("maxalt", maxGotoAlt);
  p.putDouble("park1", parkAxis1);
  p.putDouble("park2", parkAxis2);
  p.putBool("parked", parked);
  p.putUChar("loglvl", logLevel);
  p.putBool("loglx", logLx200);
  p.putBool("logalp", logAlpaca);
  for (int i = 0; i < 2; i++) {
    const AxisSettings &a = axis[i];
    p.putUShort(key(i, "ms").c_str(), a.microsteps);
    p.putDouble(key(i, "gear").c_str(), a.gearRatio);
    p.putBool(key(i, "inv").c_str(), a.invert);
    p.putUShort(key(i, "cur").c_str(), a.currentMa);
    p.putChar(key(i, "hdir").c_str(), a.homeDir);
    p.putDouble(key(i, "hang").c_str(), a.homeAngle);
    p.putUShort(key(i, "hon").c_str(), a.homeOnMv);
    p.putUShort(key(i, "hoff").c_str(), a.homeOffMv);
  }
  p.end();
}
