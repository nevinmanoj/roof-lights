#include "ac_fan_switches.h"

#include <Arduino.h>

#include "ac_fan.h"
#include "config.h"
#include "debounce.h"
#include "sinric.h"

namespace
{
    struct UnitSwitch
    {
        const char *name;
        int pin;
        bool (*available)();
        bool (*isOn)();
        bool (*setPower)(bool on);
        Debouncer sw;
    };

    UnitSwitch units[] = {
        {"AC", AC_SWITCH_PIN, acAvailable, acPower, acSetPower, {}},
        {"Fan", FAN_SWITCH_PIN, fanAvailable, fanIsOn, fanSetPower, {}},
    };

    void pollOne(UnitSwitch &u, unsigned long now)
    {
        if (!debouncerUpdate(u.sw, now))
            return;

        const bool closed = (u.sw.stable == LOW);
        bool on;
        if (AC_FAN_SWITCHES_LATCHING)
            on = closed; // closed = ON
        else if (closed)
            on = !u.isOn(); // push button: toggle on the press
        else
            return; // push button released

        if (!u.available())
        {
            Serial.printf("[SWITCH] %s: IR codes not recorded, ignored\n", u.name);
            return;
        }

        // Sent even if the controller thinks the unit is already in that state:
        // the AC frame carries the full state and the fan's on/off sequence is
        // deterministic, so a resend just corrects any drift (e.g. after the
        // handheld remote was used).
        Serial.printf("[SWITCH] %s -> %s\n", u.name, on ? "ON" : "OFF");
        if (!u.setPower(on))
            Serial.printf("[SWITCH] %s: IR send failed\n", u.name);
        sinricReportState();
    }
}

void acFanSwitchesBegin()
{
    for (auto &u : units)
        debouncerBegin(u.sw, u.pin, SWITCH_DEBOUNCE_MS);
}

void acFanSwitchesPoll()
{
    const unsigned long now = millis();
    for (auto &u : units)
        pollOne(u, now);
}
