#pragma once

#include <Arduino.h>
#include <vector>

#include "ir_code.h"

// =====================================================
//  AC + fan control over IR, replaying the codes
//  recorded with ac-fan-controller/code/Reader
//  (include/codes.h). Used by Alexa (sinric.cpp,
//  voice.cpp) and the serial console (console.cpp).
//
//  The controller only knows what it sent itself;
//  see ac-fan-controller/code/Sender/README.md,
//  "How state is tracked".
//
//  Each unit has a mains power relay on the expander
//  (AC_RELAY, FAN_RELAY). Turning it on switches the
//  relay on first and sends the IR a few seconds later;
//  turning it off sends the IR off, then drops the relay.
//  A command returns true once it is sent or scheduled.
// =====================================================

// Serial-console actions that aren't a single recorded code (temp +/-, deterministic fan on/off).
struct VirtualAction
{
    const char *name;
    bool (*available)();
    bool (*run)(String &msg);
};
extern const VirtualAction kVirtualActions[];
extern const size_t kVirtualActionCount;

// IR output + restore saved AC/fan state and their power relays.
// Call after relaysBegin().
void acFanBegin();

// Runs the AC/fan power sequences (IR after a relay power-up, relay off
// after an IR off). Call once per loop().
void acFanPoll();
const std::vector<IrCode> &recordedCodes();

// Runs a recorded code or a virtual action by name (serial console).
bool runAction(const String &name, String &msg, bool &unknown);

// ---- AC (Daikin, DAIKIN216 full-state frames) ----
bool acAvailable(); // at least one DAIKIN216 code recorded
bool acPower();
uint8_t acTemp();
bool acSetPower(bool on);
bool acSetTemp(int temp); // clamps to AC_MIN_TEMP..AC_MAX_TEMP, powers on
bool acSetCool();         // cool mode, powers on
String acStatus();
bool acDisplayAvailable(); // ac_display recorded
bool acDisplayToggle();    // display button is a toggle (raw code); no state to track

// ---- Fan (NEC; speed buttons turn it on, fan_power toggles) ----
bool fanAvailable(); // all speed codes + fan_power recorded
bool fanIsOn();      // best guess: what this controller last did
uint8_t fanSpeed();  // 1..FAN_SPEEDS, last speed used
bool fanSetPower(bool on);
bool fanSetSpeed(int speed); // 0 = off, else clamps to 1..FAN_SPEEDS
String fanStatus();
