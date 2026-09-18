#include "voice.h"

#include <Arduino.h>
#include <fauxmoESP.h>
#include <string.h>

#include "color.h"
#include "config.h"
#include "floor_lamp.h"
#include "light.h"

namespace
{
    fauxmoESP fauxmo;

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

        if (strcmp(device_name, FLOOR_LAMP_NAME) == 0)
        {
            Serial.printf("[FAUXMO] Device: %s | State: %s\n", device_name, new_state ? "ON" : "OFF");
            floorLampSetState(new_state);
            return;
        }

        Serial.printf("[FAUXMO] Unknown device: %s\n", device_name);
    }
}

void voiceBegin()
{
    fauxmo.createServer(true);
    fauxmo.setPort(80);
    fauxmo.enable(true);

    for (int i = 0; i < NUM_LIGHTS; i++)
    {
        fauxmo.addDevice(lights[i].name);
    }
    fauxmo.addDevice(FLOOR_LAMP_NAME);

    fauxmo.onSetState(onSetState);

    Serial.printf("FauxmoESP Ready! %d device(s) registered.\n", NUM_LIGHTS + 1);
}

void voicePoll()
{
    fauxmo.handle();
}
