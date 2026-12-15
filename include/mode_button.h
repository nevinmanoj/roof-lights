#pragma once

// =====================================================
//  Mode cycle button (momentary to GND, pull-up).
//  Fires cycleLightMode() once per debounced press edge
//  (HIGH -> LOW); ignored while held down.
//  Currently disabled (MODE_BUTTON_ENABLED in config.h):
//  its pin reads the fan switch.
// =====================================================
void modeButtonBegin();
void modeButtonPoll();
