#include <Arduino.h>

#include "ac_fan.h"
#include "ac_fan_switches.h"
#include "config.h"
#include "console.h"
#include "light.h"
#include "mode_button.h"
#include "net.h"
#include "relays.h"
#include "sinric.h"
#include "voice.h"

// =====================================================
//  Roof lights + AC/fan controller.
//
//  Each module owns its own pins, state and persistence:
//    light.*        CCT lights + their wall switches
//                   and power relays (RLY1..RLY4)
//    mode_button.*  cycles every light cool/neutral/warm
//                   (disabled: MODE_BUTTON_ENABLED)
//    ac_fan.*       AC (Daikin) + fan over IR, codes.h,
//                   with their power relays (RLY5, RLY6)
//    ac_fan_switches.*  AC + fan wall switches
//    relays.*       PCF8574A I/O expander (RLY1..RLY8)
//    net.*          Wi-Fi + status LED
//    voice.*        Alexa via fauxmoESP: lights and the
//                   AC display button
//    sinric.*       Alexa via Sinric Pro: AC + fan
//    console.*      serial console (send IR codes etc.)
//    storage.*      Preferences-backed light state
//    debounce.*     shared input debouncing
//    config.h       pins and tuning; src/config.cpp the
//                   light table - add/remove lights there
// =====================================================

void setup()
{
    Serial.begin(115200);
    netStatusLedBegin();

    relaysBegin(); // before anything that sets a relay
    lightsBegin();
    if (MODE_BUTTON_ENABLED) // off: its pin is the fan switch now (config.h)
        modeButtonBegin();
    acFanBegin(); // before voiceBegin()/sinricBegin(): they check which codes exist
    acFanSwitchesBegin();
    relaysPoll(); // all restored relays go out in one write

    netWifiBegin();
    voiceBegin();
    sinricBegin();
}

void loop()
{
    lightsPollSwitches();
    acFanSwitchesPoll();
    if (MODE_BUTTON_ENABLED)
        modeButtonPoll();

    voicePoll();
    sinricPoll();
    consolePoll();

    acFanPoll();
    relaysPoll();

    netWifiPoll();
}
