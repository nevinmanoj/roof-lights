#include <Arduino.h>

#include "floor_lamp.h"
#include "light.h"
#include "mode_button.h"
#include "net.h"
#include "voice.h"

// =====================================================
//  Roof lights controller.
//
//  Each module owns its own pins, state and persistence:
//    light.*        CCT lights + their wall switches
//    floor_lamp.*   relay-driven lamp + its wall switch
//    mode_button.*  cycles every light cool/neutral/warm
//    net.*          Wi-Fi + status LED
//    voice.*        Alexa bridge (fauxmoESP)
//    storage.*      Preferences-backed saved state
//    debounce.*     shared input debouncing
//    config.h       pins and tuning; src/config.cpp the
//                   light table - add/remove lights there
// =====================================================

void setup()
{
    Serial.begin(115200);
    netStatusLedBegin();

    lightsBegin();
    floorLampBegin();
    modeButtonBegin();

    netWifiBegin();
    voiceBegin();
}

void loop()
{
    lightsPollSwitches();
    floorLampPollSwitch();
    modeButtonPoll();

    voicePoll();

    netWifiPoll();
}
