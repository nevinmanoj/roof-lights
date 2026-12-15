#pragma once

#include <stdint.h>

// =====================================================
//  Hardware + tuning constants for the whole firmware.
//  Pin numbers and timings live here; the light table
//  itself is in src/config.cpp.
// =====================================================

// --- Debounce timings ---
constexpr unsigned long SWITCH_DEBOUNCE_MS = 40;
constexpr unsigned long MODE_BUTTON_DEBOUNCE_MS = 40;

// --- AC + fan wall switches (to GND, internal pull-up) ---
// AC:  GPIO18 = LJ2 pin 2, GND on LJ2 pin 1 (was the floor lamp switch).
// Fan: GPIO21 = LJ3 pin 2 (was the mode button). LJ3 has no GND pin:
//      take the fan switch's GND from LJ2 pin 1 as well.
// LJ3 pin 1 (GPIO19, the old floor lamp relay output) is now unused.
constexpr int AC_SWITCH_PIN = 18;
constexpr int FAN_SWITCH_PIN = 21;
// true  = on/off switches: closed = ON, open = OFF. Like the light
//         switches, whichever of switch/Alexa acted last wins.
// false = push buttons: every press toggles.
constexpr bool AC_FAN_SWITCHES_LATCHING = true;

// --- Mode cycle button (momentary to GND, pull-up) ---
// Disabled: its pin now reads the fan switch. To bring it back, give it
// a free pin here and set MODE_BUTTON_ENABLED to true.
constexpr bool MODE_BUTTON_ENABLED = false;
constexpr int MODE_BUTTON_PIN = 21;
static_assert(!MODE_BUTTON_ENABLED || (MODE_BUTTON_PIN != AC_SWITCH_PIN && MODE_BUTTON_PIN != FAN_SWITCH_PIN),
              "the mode button shares a pin with the AC or fan switch");

// --- Wi-Fi status LED + reconnect cadence ---
// LED: ON = disconnected, OFF = connected; it also flips briefly on every IR send.
constexpr int WIFI_LED_PIN = 2;
constexpr const char *WIFI_HOSTNAME = "roof-lights";     // name in the router's client list
constexpr unsigned long WIFI_ATTEMPT_MS = 15000;         // time per connection attempt before retrying
constexpr unsigned long WIFI_DROP_GRACE_MS = 30000;      // after a drop, let the ESP32's auto-reconnect try first
constexpr unsigned WIFI_SCAN_EVERY_ATTEMPTS = 4;         // print a network scan every N failed attempts

// =====================================================
//  AC + fan over IR (from ac-fan-controller/code/Sender).
//  GPIO4 -> 470R -> S8050 base (10k base->GND);
//  5V -> 33R -> 2x IR LED -> S8050 collector.
//  Recorded codes are in include/codes.h.
// =====================================================
constexpr int IR_LED_PIN = 4;
constexpr int AC_MIN_TEMP = 18; // range for temp +/- and Alexa "set AC to N"
constexpr int AC_MAX_TEMP = 30;
constexpr int FAN_SPEEDS = 6;   // fan_speed_1..5 + fan_speed_max

// =====================================================
//  Relay outputs: PCF8574 (U16, A0-A2 = GND). The schematic
//  and the chip's marking both say PCF8574AN (would be 0x38),
//  but the fitted chip answers at 0x20 like a plain PCF8574:
//  a relabelled part. A genuine PCF8574A needs 0x38 here.
//  On the expansion board, I2C through the level shifter
//  (J13). P0..P7 = RLY1..RLY8 on J11, active-LOW relay
//  module inputs. The expander powers up with every pin
//  HIGH, so all relays start OFF.
//  Relay numbers below are 1-based, as on the schematic.
//    RLY1..RLY4  roof lights (relay column in src/config.cpp)
//    RLY5        AC power
//    RLY6        fan power
//    RLY7, RLY8  unused (stay OFF)
// =====================================================
constexpr int I2C_SDA_PIN = 16;
constexpr int I2C_SCL_PIN = 17;
constexpr uint8_t RELAY_EXPANDER_ADDR = 0x20; // PCF8574A would be 0x38
constexpr int RELAY_COUNT = 8;
constexpr unsigned long RELAY_RESYNC_MS = 5000; // rewrite all outputs this often, in case the expander reset

constexpr int AC_RELAY = 5;
constexpr int FAN_RELAY = 6;

// AC / fan power sequence. ON: relay on, wait, then send the IR command
// (only when the relay was off; if it's already on, IR goes out at once).
// OFF: send the IR off command, wait, then relay off.
constexpr unsigned long AC_POWER_ON_DELAY_MS = 4000;
constexpr unsigned long AC_POWER_OFF_DELAY_MS = 10000; // lets the indoor unit close its flap first
constexpr unsigned long FAN_POWER_ON_DELAY_MS = 4000;
constexpr unsigned long FAN_POWER_OFF_DELAY_MS = 2000;

// Alexa via Sinric Pro (cloud) for the AC and the fan. Keys and device
// IDs come from .env through load_env.py; empty = Sinric disabled.
#ifndef SINRIC_APP_KEY
#define SINRIC_APP_KEY ""
#endif
#ifndef SINRIC_APP_SECRET
#define SINRIC_APP_SECRET ""
#endif
#ifndef SINRIC_AC_ID
#define SINRIC_AC_ID ""
#endif
#ifndef SINRIC_FAN_ID
#define SINRIC_FAN_ID ""
#endif

// 1 = Sinric device type "Fan"          -> "Alexa, set fan speed to 3"   (speed 1..6)
// 0 = Sinric device type "Fan (non-US)" -> "Alexa, set fan to 50 percent" (0..100% mapped to 6 speeds)
// Must match the device type created in the Sinric Pro portal.
#define ALEXA_FAN_SPEED_RANGE 1

// AC display button: a local fauxmoESP device next to the lights.
// Every on/off command presses the button once (it cycles display modes).
constexpr const char *AC_DISPLAY_NAME = "AC Display";

// =====================================================
//  Colour temperature (mireds).
//  The thresholds decide which mode a ct value belongs
//  to; the presets are what each mode sets ct to.
//  applyLightSettings() and classifyMode() both read
//  these, so the two can no longer drift apart.
// =====================================================
constexpr int CT_COOL_THRESHOLD = 180;    // ct <  this  -> cool
constexpr int CT_NEUTRAL_THRESHOLD = 250; // ct <= this  -> neutral, else warm

constexpr int CT_COOL_PRESET = 150;
constexpr int CT_NEUTRAL_PRESET = 250;
constexpr int CT_WARM_PRESET = 370;

constexpr int LIGHT_DEFAULT_CT = CT_NEUTRAL_PRESET;
