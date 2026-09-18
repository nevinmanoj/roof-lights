#pragma once

// =====================================================
//  Mode cycle button (momentary to GND, pull-up).
//  Fires cycleLightMode() once per debounced press edge
//  (HIGH -> LOW); ignored while held down.
// =====================================================
void modeButtonBegin();
void modeButtonPoll();
