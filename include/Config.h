// MyMount project configuration.
// Settings marked [web] are only defaults: they can be changed on the web page and the
// stored values then take precedence. Everything else is fixed at compile time.
#pragma once

// ---------------------------------------------------------------------------
// Mechanics
// ---------------------------------------------------------------------------
// Gear ratio = total reduction, motor revolutions per one revolution of the axis
// (e.g. 3:1 belt stage x 144:1 worm = 432).

#define RA_MOTOR_STEP_ANGLE   0.9     // degrees per full step (1.8 or 0.9)
#define RA_MICROSTEPS         32      // [web] 1,2,4,8,16,32,64,128,256
#define RA_GEAR_RATIO         300     // [web]
#define RA_INVERT_DIR         false   // [web] flip if the axis turns the wrong way (see README)

#define DEC_MOTOR_STEP_ANGLE  0.9
#define DEC_MICROSTEPS        128     // [web]
#define DEC_GEAR_RATIO        100     // [web]
#define DEC_INVERT_DIR        false   // [web]

#define MIN_GEAR_RATIO        1.0     // accepted range for the web setting
#define MAX_GEAR_RATIO        10000.0

// ---------------------------------------------------------------------------
// TMC2209 drivers
// ---------------------------------------------------------------------------
#define RA_RUN_CURRENT_MA     500     // [web] RMS motor current
#define DEC_RUN_CURRENT_MA    500     // [web]
#define MIN_RUN_CURRENT_MA    100     // accepted range for the web setting
#define MAX_RUN_CURRENT_MA    1700    // about the most the TMC2209 can set with 0.11 ohm sense resistors
#define HOLD_CURRENT_FRACTION 0.5     // standstill current as a fraction of run current
#define TMC_R_SENSE           0.11f   // sense resistor on the E4
#define TMC_STEALTHCHOP       true    // false = spreadCycle (more torque at speed, noisier)

// ---------------------------------------------------------------------------
// Motion
// ---------------------------------------------------------------------------
#define MAX_SLEW_RATE         5.0     // deg/s, hard upper limit for goto and manual moves
#define MAX_STEP_RATE         200000.0  // steps/s the step generator can produce; an axis whose
                                        // microsteps and gear ratio would need more is slowed down
#define SLEW_ACCELERATION     2.0     // deg/s^2
#define CENTER_RATE_SIDEREAL  16.0    // LX200 "centre" rate, multiples of sidereal

// ---------------------------------------------------------------------------
// Homing (switches on the E4 X-MIN and Y-MIN connectors)
// ---------------------------------------------------------------------------
// The mount's home position is counterweight down, telescope pointing at the pole.
// *_HOME_SWITCH_ANGLE is where the axis is (degrees from that home position, in the
// axis' positive direction) at the moment its switch triggers.
//
// The switches are analog reflective sensors (QRE1113 modules, with their own pull-up
// removed so the E4's 10k pull-up to 3.3V is the only one), read with the ADC in millivolts.
// The output falls as more light is reflected, so with HOME_SWITCH_ACTIVE_LOW the switch
// turns on when the reading falls to *_HOME_ON_MV or below, and off again only when it
// rises to *_HOME_OFF_MV or above. The gap between the two stops it flickering at the
// edge of the target. (Active high reverses this: on at or above ON, off at or below OFF.)
// Use the live readings on the web page to choose the levels.
#define HOME_SWITCH_ACTIVE_LOW   true
#define RA_HOME_SEARCH_DIR       1       // [web] +1 or -1: direction to travel to find the switch
#define RA_HOME_SWITCH_ANGLE     0.0     // [web] -180..180
#define RA_HOME_MAX_TRAVEL       200.0   // deg, give up if the switch is not found within this
#define RA_HOME_ON_MV            1200    // [web] sensor level that turns the switch on, mV
#define RA_HOME_OFF_MV           1800    // [web] sensor level that turns it off again, mV
#define DEC_HOME_SEARCH_DIR      1       // [web]
#define DEC_HOME_SWITCH_ANGLE    0.0     // [web]
#define DEC_HOME_MAX_TRAVEL      380.0
#define DEC_HOME_ON_MV           1200    // [web]
#define DEC_HOME_OFF_MV          1800    // [web]
#define HOME_MAX_MV              3300    // highest level the web settings accept
#define HOME_MIN_GAP_MV          50      // smallest allowed gap between the on and off levels
#define HOMING_FAST_RATE         2.0     // deg/s
#define HOMING_SLOW_RATE         0.1     // deg/s, final approach

// ---------------------------------------------------------------------------
// [web] Site, network and rate defaults
// ---------------------------------------------------------------------------
#define DEFAULT_WIFI_SSID        ""  // empty = start own access point
#define DEFAULT_WIFI_PASSWORD    ""
#define DEFAULT_HOSTNAME         "diymount"   // also the access point name
#define AP_PASSWORD              "password123" // min 8 characters
#define DEFAULT_LATITUDE         52          // deg, north positive
#define DEFAULT_LONGITUDE        -1.6        // deg, east positive
#define DEFAULT_ELEVATION        0.0         // m
#define DEFAULT_GUIDE_RATE       0.5         // multiples of sidereal
#define DEFAULT_SLEW_RATE        2.0         // deg/s
#define DEFAULT_MERIDIAN_LIMIT   20.0        // minutes of time the mount may track/slew past the meridian (4 min = 1 deg)
#define DEFAULT_MIN_GOTO_ALT     0.0         // deg, gotos below this altitude are refused
#define DEFAULT_MAX_GOTO_ALT     90.0        // deg, gotos above this altitude are refused

#define NTP_SERVER               "pool.ntp.org"   // used when connected to a WiFi network

// ---------------------------------------------------------------------------
// Serial (LX200) - the E4's USB port
// ---------------------------------------------------------------------------
#define LX200_BAUD               9600

// ---------------------------------------------------------------------------
// FYSETC E4 pins (RA = X driver, Dec = Y driver)
// ---------------------------------------------------------------------------
#define PIN_RA_STEP        27
#define PIN_RA_DIR         26
#define PIN_DEC_STEP       33
#define PIN_DEC_DIR        32
#define PIN_MOTOR_ENABLE   25    // shared by all four drivers, active low
#define PIN_RA_HOME        34    // X-MIN (input only, ADC1, 10k pull-up and 100R series on the board)
#define PIN_DEC_HOME       35    // Y-MIN (ADC1)
#define PIN_TMC_RX         21
#define PIN_TMC_TX         22
#define TMC_BAUD           115200
#define RA_TMC_ADDRESS     1     // X driver UART address on the E4
#define DEC_TMC_ADDRESS    3     // Y driver UART address on the E4
#define PIN_STATUS_LED     13    // status LED; -1 = none. Set to the LED's GPIO.
#define STATUS_LED_ON      HIGH  // level that lights the LED

#define FIRMWARE_NAME      "DIYMount"
#define FIRMWARE_VERSION   "1.0"
