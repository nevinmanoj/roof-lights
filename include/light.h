#pragma once

#include "debounce.h"

// =====================================================
//  A single CCT light: two channels (warm / cool) driven
//  as on/off, a latching wall switch, and a power relay
//  on the I/O expander that is ON whenever either channel
//  is ON. The table of actual lights is in src/config.cpp.
// =====================================================
struct Light
{
    const char *name;
    int pinWarm;
    int pinCool;
    int pinSwitch;
    int relay; // 1..RELAY_COUNT, or 0 for none
    bool state;
    int ct;

    // Set at boot by lightsBegin(), not in the table.
    Debouncer sw;
};

extern Light lights[];
extern const int NUM_LIGHTS;

enum LightMode
{
    MODE_COOL,
    MODE_NEUTRAL,
    MODE_WARM
};

// Pin setup, restore of saved state, and switch baselining.
void lightsBegin();

// Drives the warm/cool pins from lights[idx].state and .ct.
void applyLightSettings(int idx);

// Persists / restores lights[idx].state and .ct.
void saveLightSettings(int idx);
void loadLightSettings(int idx);

// Advances every light to the next mode: cool -> neutral -> warm -> cool.
void cycleLightMode();

// Polls every wall switch; call once per loop().
void lightsPollSwitches();

// Returns the index of the light with this name, or -1.
int findLightByName(const char *name);
