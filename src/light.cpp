#include "light.h"

#include <Arduino.h>
#include <string.h>

#include "config.h"
#include "relays.h"
#include "storage.h"

namespace
{
    // =====================================================
    //  Mode <-> CT mapping. Both directions read the same
    //  thresholds from config.h as applyLightSettings().
    // =====================================================
    LightMode classifyMode(int ct)
    {
        if (ct < CT_COOL_THRESHOLD)
            return MODE_COOL;
        if (ct <= CT_NEUTRAL_THRESHOLD)
            return MODE_NEUTRAL;
        return MODE_WARM;
    }

    int ctForMode(LightMode mode)
    {
        switch (mode)
        {
        case MODE_COOL:
            return CT_COOL_PRESET;
        case MODE_NEUTRAL:
            return CT_NEUTRAL_PRESET;
        default:
            return CT_WARM_PRESET;
        }
    }
}

void lightsBegin()
{
    for (int i = 0; i < NUM_LIGHTS; i++)
    {
        pinMode(lights[i].pinWarm, OUTPUT);
        pinMode(lights[i].pinCool, OUTPUT);

        loadLightSettings(i);
        applyLightSettings(i);

        // Baseline the switch reading without touching the loaded state -
        // saved state wins at boot; switches only act on a later change.
        debouncerBegin(lights[i].sw, lights[i].pinSwitch, SWITCH_DEBOUNCE_MS);
    }
}

void applyLightSettings(int idx)
{
    Light &l = lights[idx];

    bool warm = false;
    bool cool = false;

    if (l.state)
    {
        Serial.printf("[%s] Applying CT: %d\n", l.name, l.ct);

        switch (classifyMode(l.ct))
        {
        case MODE_COOL:
            cool = true;
            break;
        case MODE_NEUTRAL:
            warm = true;
            cool = true;
            break;
        case MODE_WARM:
            warm = true;
            break;
        }
    }

    digitalWrite(l.pinWarm, warm ? HIGH : LOW);
    digitalWrite(l.pinCool, cool ? HIGH : LOW);

    // Power relay: ON while either channel is ON.
    relaySet(l.relay, warm || cool);
}

void saveLightSettings(int idx)
{
    storageSaveLight(idx, lights[idx].state, lights[idx].ct);
}

void loadLightSettings(int idx)
{
    storageLoadLight(idx, lights[idx].state, lights[idx].ct);
}

// =====================================================
//  Advance every light to the next mode in the cycle:
//  cool -> neutral -> warm -> cool ...
//  Current mode = majority vote among lights that are ON
//  (ties broken cool > neutral > warm). On/off state is
//  never touched, only ct.
// =====================================================
void cycleLightMode()
{
    int votes[3] = {0, 0, 0};
    for (int i = 0; i < NUM_LIGHTS; i++)
    {
        if (lights[i].state)
            votes[classifyMode(lights[i].ct)]++;
    }

    LightMode current = MODE_COOL;
    int bestVotes = -1;
    for (int m = MODE_COOL; m <= MODE_WARM; m++)
    {
        if (votes[m] > bestVotes)
        {
            bestVotes = votes[m];
            current = (LightMode)m;
        }
    }

    LightMode next = (LightMode)((current + 1) % 3);
    int newCt = ctForMode(next);

    Serial.printf("[MODE] Cycling all lights to mode %d (ct=%d)\n", next, newCt);

    for (int i = 0; i < NUM_LIGHTS; i++)
    {
        lights[i].ct = newCt;
        applyLightSettings(i);
        saveLightSettings(i);
    }
}

// =====================================================
//  Manual switch handling.
//  Latching switches: HIGH (pull-up, open) = OFF, LOW (closed to GND) = ON.
//  Whichever of switch/Alexa acted most recently wins - both paths just
//  set l.state and call applyLightSettings()/saveLightSettings().
// =====================================================
void lightsPollSwitches()
{
    unsigned long now = millis();

    for (int i = 0; i < NUM_LIGHTS; i++)
    {
        Light &l = lights[i];

        if (!debouncerUpdate(l.sw, now))
            continue;

        bool newState = (l.sw.stable == LOW); // closed = ON
        if (newState != l.state)
        {
            l.state = newState;
            Serial.printf("[SWITCH] %s -> %s\n", l.name, l.state ? "ON" : "OFF");
            applyLightSettings(i);
            saveLightSettings(i);
        }
    }
}

int findLightByName(const char *name)
{
    for (int i = 0; i < NUM_LIGHTS; i++)
    {
        if (strcmp(lights[i].name, name) == 0)
            return i;
    }
    return -1;
}
