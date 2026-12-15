#pragma once
#include "ir_code.h"

// Recorded IR codes. Paste the lines printed by the Reader project between the braces, one per action.
// Any name here can be sent from the serial console (type it + Enter; 'list' shows them all).
// src/ac_fan.cpp looks some up by name, so keep these:
//   fan_power, fan_speed_1..5, fan_speed_max   fan on/off/speed (Alexa + fan_on/fan_off)
//   ac_display                                 AC display toggle (Alexa "AC Display")
//   ac_on                                      AC template: the first powered-on DAIKIN216 code;
//                                              temp +/-, on/off and Alexa edit power + temp in it
//
// Format: { "name", protocol, value, bits, {state bytes}, {raw timings} },
//
// Examples of what the Reader prints:
//   { "fan_power", static_cast<decode_type_t>(3) /* NEC */, 0x20DF10EFULL, 32, {}, {} },
//   { "ac_on", static_cast<decode_type_t>(...) /* SOME_AC */, 0, 104, {0xC3,0x..}, {} },
//   { "fan_timer", static_cast<decode_type_t>(-1) /* RAW */, 0, 0, {}, {9000,4500,560,...} },

static const std::vector<IrCode> kCodes = {
    // fan: ON/OFF
    {"fan_power", static_cast<decode_type_t>(3) /* NEC */, 0xCF8976ULL, 32, {}, {}},

    // fan: speed 1
    {"fan_speed_1", static_cast<decode_type_t>(3) /* NEC */, 0xCFD12EULL, 32, {}, {}},

    // fan: speed 2
    {"fan_speed_2", static_cast<decode_type_t>(3) /* NEC */, 0xCF09F6ULL, 32, {}, {}},

    // fan: speed 3
    {"fan_speed_3", static_cast<decode_type_t>(3) /* NEC */, 0xCF51AEULL, 32, {}, {}},

    // fan: speed 4
    {"fan_speed_4", static_cast<decode_type_t>(3) /* NEC */, 0xCFC936ULL, 32, {}, {}},

    // fan: speed 5
    {"fan_speed_5", static_cast<decode_type_t>(3) /* NEC */, 0xCF11EEULL, 32, {}, {}},

    // fan: speed max
    {"fan_speed_max", static_cast<decode_type_t>(3) /* NEC */, 0xCFF10EULL, 32, {}, {}},

    // ---- AC: Daikin (DAIKIN216). Mode Cool, Fan Auto, Swing(V) Off, Swing(H) Off. ----
    // Every frame carries the WHOLE state, so the AC takes mode, fan + swing from ac_on on every
    // Sender command (temp +/-, on/off, Alexa). Keep byte 16 matching how the real remote is set.
    // Byte 13 bit 0 = power, byte 14 = temp * 2, byte 16 = fan (high nibble: A = auto, B = quiet,
    // 1..5 = speed) + swing V (low nibble: F = on, 0 = off), last byte = sum of bytes 8..25 (checksum).
    // From a remote recording (24C, temp +) with the temp set to 25C. Older recordings had
    // byte 16 = 0xBF (fan Quiet + swing on), which made temp +/- switch the AC to quiet/swing.

    // ac: on, 25C - the AC template (must be the first powered-on DAIKIN216 code)
    {"ac_on", static_cast<decode_type_t>(61) /* DAIKIN216 */, 0, 216, {0x11, 0xDA, 0x27, 0xF0, 0x00, 0x00, 0x00, 0x02, 0x11, 0xDA, 0x27, 0x00, 0x00, 0x31, 0x32, 0x00, 0xA0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC2, 0x00, 0x00, 0xD7}, {}},

    // ac: off, 25C
    {"ac_off", static_cast<decode_type_t>(61) /* DAIKIN216 */, 0, 216, {0x11, 0xDA, 0x27, 0xF0, 0x00, 0x00, 0x00, 0x02, 0x11, 0xDA, 0x27, 0x00, 0x00, 0x30, 0x32, 0x00, 0xA0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC2, 0x00, 0x00, 0xD6}, {}},

    // ac: display toggle - cycles what the unit's display shows (recorded as ac_7; ac_8 was bit-identical)
    {"ac_display", static_cast<decode_type_t>(-1) /* RAW */, 0, 0, {}, {3430, 1770, 398, 1354, 398, 514, 370, 514, 370, 516, 366, 1382, 374, 510, 370, 516, 370, 514, 370, 514, 368, 1354, 396, 516, 372, 1352, 400, 1354, 398, 516, 368, 1354, 398, 1358, 396, 1356, 396, 1356, 394, 1356, 400, 516, 364, 520, 370, 1350, 402, 514, 370, 516, 368, 514, 368, 516, 370, 514, 370, 516, 368, 1352, 454, 1302, 394, 1362, 446, 1304, 396, 516, 366, 518, 370, 514, 370, 516, 368, 516, 368, 516, 368, 518, 366, 518, 370, 512, 370, 514, 370, 516, 370, 512, 368, 516, 370, 514, 420, 466, 420, 464, 422, 464, 366, 518, 422, 460, 422, 462, 370, 516, 368, 514, 424, 462, 420, 462, 424, 462, 424, 1300, 450, 462, 422, 462, 422, 464, 420, 462, 424, 462, 418, 462, 424, 28348, 3500, 1716, 458, 1300, 450, 462, 422, 458, 424, 464, 424, 1300, 450, 462, 424, 458, 422, 462, 422, 462, 424, 1300, 452, 460, 422, 1302, 452, 1300, 454, 460, 422, 1304, 448, 1330, 422, 1302, 452, 1302, 452, 1300, 452, 462, 422, 464, 424, 1298, 454, 460, 422, 462, 420, 462, 424, 460, 422, 462, 422, 462, 422, 462, 420, 464, 422, 464, 420, 460, 426, 460, 420, 462, 420, 1330, 424, 460, 422, 464, 424, 458, 422, 462, 422, 1300, 452, 1302, 450, 1304, 452, 460, 420, 466, 420, 1300, 452, 464, 420, 1302, 452, 464, 418, 462, 422, 464, 420, 462, 418, 464, 422, 464, 418, 464, 420, 464, 394, 488, 420, 1304, 452, 460, 420, 464, 424, 1300, 448, 464, 418, 1304, 452, 1302, 448, 1304, 450}},

};
