// Runtime settings stored in flash (NVS). Defaults come from Config.h.
//
// The settings are changed from more than one task (LX200 on core 1, web and Alpaca on
// core 0). Hold a SettingsLock while changing the String fields or several fields that
// belong together; save() takes the lock itself.
#pragma once
#include <Arduino.h>

// Per-axis settings. Index 0 = RA, 1 = Dec.
struct AxisSettings {
  uint16_t microsteps;   // 1..256, power of two          (applied at restart)
  double gearRatio;      // motor revs per axis rev        (applied at restart)
  bool invert;           // reverse the motor direction    (applied at restart)
  uint16_t currentMa;    // RMS run current                (applied immediately)
  int8_t homeDir;        // +1 / -1: home search direction (applied at the next home search)
  double homeAngle;      // axis angle when the switch triggers, deg (next home search)
  uint16_t homeOnMv;     // home sensor level that turns the switch on, mV  (applied immediately)
  uint16_t homeOffMv;    // home sensor level that turns it off again, mV   (applied immediately)
};

struct Settings {
  String ssid;
  String password;
  String hostname;
  double latitude;        // deg, north positive
  double longitude;       // deg, east positive
  double elevation;       // m
  double guideRate;       // multiples of sidereal
  double slewRate;        // deg/s
  double meridianLimit;   // minutes of time past the meridian, 0..120
  double minGotoAlt;      // deg, -30..90: gotos below this are refused
  double maxGotoAlt;      // deg, minGotoAlt..90: gotos above this are refused
  double parkAxis1;       // park position, mechanical axis angles in deg (0, 0 = home)
  double parkAxis2;
  bool parked;            // mount was parked: it starts at the park position after a restart
  uint8_t logLevel;       // Log::Level: 0 debug, 1 info, 2 warning, 3 error
  bool logLx200;          // log LX200 commands and replies
  bool logAlpaca;         // log Alpaca requests and responses
  AxisSettings axis[2];

  void load();
  void save();
  void sanitize();

  double meridianLimitDeg() const { return meridianLimit * 0.25; }

  // Microsteps per degree of axis rotation for the given axis settings.
  static double stepsPerDeg(int axisIndex, const AxisSettings &a);
};

extern Settings settings;

// Recursive, so code that holds it may call save().
struct SettingsLock {
  SettingsLock();
  ~SettingsLock();
  SettingsLock(const SettingsLock &) = delete;
  SettingsLock &operator=(const SettingsLock &) = delete;
};
