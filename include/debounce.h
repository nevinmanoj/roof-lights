#pragma once

#include <Arduino.h>

// =====================================================
//  Shared debounce state for one input pin.
//  Every manual switch and the mode button run through
//  this, so the timing rules live in exactly one place.
// =====================================================
struct Debouncer
{
    int pin;
    unsigned long debounceMs;

    int lastRaw;
    int stable;
    unsigned long lastChangeMs;
};

// Configures the pin as INPUT_PULLUP and baselines the debounce state
// to whatever the pin currently reads, so a level that was already
// present at boot does not count as a change.
void debouncerBegin(Debouncer &d, int pin, unsigned long debounceMs);

// Samples the pin. Returns true exactly once per debounced transition,
// at which point d.stable holds the new level.
bool debouncerUpdate(Debouncer &d, unsigned long now);
