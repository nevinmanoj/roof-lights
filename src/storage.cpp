#include "storage.h"

#include <Arduino.h>
#include <Preferences.h>

#include "config.h"

namespace
{
    Preferences prefs;

    constexpr const char *NAMESPACE = "cct_lights";
    constexpr const char *FLOOR_LAMP_STATE_KEY = "sstate0";

    void lightKeys(int idx, char (&keyState)[16], char (&keyCt)[16])
    {
        snprintf(keyState, sizeof(keyState), "state%d", idx);
        snprintf(keyCt, sizeof(keyCt), "ct%d", idx);
    }
}

void storageSaveLight(int idx, bool state, int ct)
{
    char keyState[16], keyCt[16];
    lightKeys(idx, keyState, keyCt);

    prefs.begin(NAMESPACE, false);
    prefs.putBool(keyState, state);
    prefs.putInt(keyCt, ct);
    prefs.end();
}

void storageLoadLight(int idx, bool &state, int &ct)
{
    char keyState[16], keyCt[16];
    lightKeys(idx, keyState, keyCt);

    prefs.begin(NAMESPACE, false);
    state = prefs.getBool(keyState, false);
    ct = prefs.getInt(keyCt, LIGHT_DEFAULT_CT);
    prefs.end();
}

void storageSaveFloorLamp(bool state)
{
    prefs.begin(NAMESPACE, false);
    prefs.putBool(FLOOR_LAMP_STATE_KEY, state);
    prefs.end();
}

bool storageLoadFloorLamp()
{
    prefs.begin(NAMESPACE, false);
    bool state = prefs.getBool(FLOOR_LAMP_STATE_KEY, false);
    prefs.end();
    return state;
}
