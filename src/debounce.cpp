#include "debounce.h"

void debouncerBegin(Debouncer &d, int pin, unsigned long debounceMs)
{
    // No-op for the pull-up on input-only pins (GPIO 34-39);
    // those need an external one. See src/config.cpp.
    pinMode(pin, INPUT_PULLUP);

    d.pin = pin;
    d.debounceMs = debounceMs;
    d.lastRaw = digitalRead(pin);
    d.stable = d.lastRaw;
    d.lastChangeMs = millis();
}

bool debouncerUpdate(Debouncer &d, unsigned long now)
{
    int raw = digitalRead(d.pin);
    if (raw != d.lastRaw)
    {
        d.lastRaw = raw;
        d.lastChangeMs = now;
    }

    if (d.stable != d.lastRaw && (now - d.lastChangeMs) > d.debounceMs)
    {
        d.stable = d.lastRaw;
        return true;
    }

    return false;
}
