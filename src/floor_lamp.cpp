#include "floor_lamp.h"

#include <Arduino.h>

#include "config.h"
#include "debounce.h"
#include "storage.h"

namespace
{
    bool state = false;
    Debouncer sw;

    void applyState()
    {
        digitalWrite(FLOOR_LAMP_RELAY_PIN, state ? HIGH : LOW); // active-HIGH relay
    }
}

void floorLampBegin()
{
    pinMode(FLOOR_LAMP_RELAY_PIN, OUTPUT);

    state = storageLoadFloorLamp();
    applyState();

    // Saved state wins at boot; the switch only acts on a later change.
    debouncerBegin(sw, FLOOR_LAMP_SWITCH_PIN, SWITCH_DEBOUNCE_MS);
}

void floorLampSetState(bool on)
{
    state = on;
    applyState();
    storageSaveFloorLamp(state);
}

// Same latching-switch convention as lightsPollSwitches().
void floorLampPollSwitch()
{
    if (!debouncerUpdate(sw, millis()))
        return;

    bool newState = (sw.stable == LOW); // closed = ON
    if (newState != state)
    {
        Serial.printf("[SWITCH] %s -> %s\n", FLOOR_LAMP_NAME, newState ? "ON" : "OFF");
        floorLampSetState(newState);
    }
}
