#pragma once

// =====================================================
//  AC + fan wall switches (AC_SWITCH_PIN, FAN_SWITCH_PIN
//  and AC_FAN_SWITCHES_LATCHING in config.h).
//  They go through the same power sequence as Alexa
//  (relay on, wait, IR) and report the new state to
//  Sinric so the Alexa app stays in sync.
//  Like the light switches, they act only when flipped:
//  at boot the saved AC/fan state wins.
// =====================================================
void acFanSwitchesBegin();

// Polls both switches; call once per loop().
void acFanSwitchesPoll();
