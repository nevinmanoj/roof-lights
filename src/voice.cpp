#include "voice.h"

#include <Arduino.h>
#include <WiFi.h>
#include <fauxmoESP.h>
#include <string.h>

#include "ac_fan.h"
#include "color.h"
#include "config.h"
#include "light.h"

namespace
{
    fauxmoESP fauxmo;

    // Fixed slot for the AC Display's unique ID (see voiceBegin()).
    constexpr unsigned AC_DISPLAY_FAUXMO_SLOT = 0xAC;

    bool displayEnabled = false;
    // Set in fauxmo's async TCP task, handled in voicePoll(): IR is sent from
    // loop() only, so two frames never go out at once.
    volatile bool displayPressPending = false;
    bool wifiWasUp = false;

    // A single callback handles every device, matched by name.
    void onSetState(unsigned char device_id, const char *device_name, bool new_state,
                    unsigned char value, byte *rgb)
    {
        int idx = findLightByName(device_name);
        if (idx >= 0)
        {
            Serial.printf("[FAUXMO] Device: %s | State: %s | Value: %d | RGB: [%d, %d, %d]\n",
                          device_name,
                          new_state ? "ON" : "OFF",
                          value,
                          rgb[0], rgb[1], rgb[2]);

            lights[idx].state = new_state;

            if (new_state && (rgb[0] > 0 || rgb[1] > 0 || rgb[2] > 0))
            {
                lights[idx].ct = rgbToMireds(rgb[0], rgb[1], rgb[2]);
            }

            applyLightSettings(idx);
            saveLightSettings(idx);
            return;
        }

        // The remote's display button cycles modes, so every on/off command
        // presses it once; the on/off shown in the Alexa app means nothing.
        if (displayEnabled && strcmp(device_name, AC_DISPLAY_NAME) == 0)
        {
            Serial.printf("[FAUXMO] Device: %s | press\n", device_name);
            displayPressPending = true;
            return;
        }

        Serial.printf("[FAUXMO] Unknown device: %s\n", device_name);
    }
}

void voiceBegin()
{
    fauxmo.createServer(true);
    fauxmo.setPort(80); // Echo (gen 3+) only talks to Hue bridges on port 80

    for (int i = 0; i < NUM_LIGHTS; i++)
    {
        fauxmo.addDevice(lights[i].name);
    }
    int devices = NUM_LIGHTS;

    if (acDisplayAvailable())
    {
        const unsigned char id = fauxmo.addDevice(AC_DISPLAY_NAME);

        // fauxmo builds a device's unique ID from its list position, and Alexa
        // matches devices by that ID. The position after the lights used to be
        // the floor lamp, which Alexa may still remember under that name, so the
        // AC Display gets an ID no list position will reach: "floor lamp" can
        // never press the display, and adding lights never moves it.
        char uid[FAUXMO_DEVICE_UNIQUE_ID_LENGTH];
        snprintf(uid, sizeof(uid), "%02X:%s:%s", AC_DISPLAY_FAUXMO_SLOT, WiFi.macAddress().c_str(), "00:00");
        fauxmo.setDeviceUniqueId(id, uid);

        displayEnabled = true;
        devices++;
    }
    else
    {
        Serial.println("[FAUXMO] ac_display code missing - AC Display disabled");
    }

    fauxmo.onSetState(onSetState);

    // Started by voicePoll() once Wi-Fi is up.
    Serial.printf("FauxmoESP Ready! %d device(s) registered (starts when Wi-Fi connects).\n", devices);
}

void voicePoll()
{
    const bool up = WiFi.status() == WL_CONNECTED;

    // fauxmo joins the Hue discovery multicast group in enable(); redo it after every (re)connect,
    // since joining before the network is up (or across a drop) can leave the Echo unable to find it.
    if (up && !wifiWasUp)
    {
        fauxmo.enable(false);
        fauxmo.enable(true);
        Serial.println("[FAUXMO] listening for Echo discovery");
    }
    wifiWasUp = up;

    if (displayPressPending)
    {
        displayPressPending = false;
        acDisplayToggle();
    }

    if (up)
        fauxmo.handle();
}
