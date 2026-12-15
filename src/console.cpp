#include "console.h"

#include <Arduino.h>
#include <WiFi.h>

#include "ac_fan.h"
#include "net.h"
#include "relays.h"
#include "sinric.h"

namespace
{
    String lineBuf;

    // Leave the network properly before rebooting.
    void cleanRestart()
    {
        Serial.flush();
        WiFi.disconnect(true);
        delay(500);
        ESP.restart();
    }

    void handleLine(const String &line)
    {
        if (line == "scan")
        {
            netScanReport();
            return;
        }
        if (line == "i2c")
        {
            relaysScanBus();
            return;
        }
        if (line == "restart")
        {
            Serial.println("Restarting (clean Wi-Fi disconnect)...");
            cleanRestart();
        }
        if (line == "status")
        {
            Serial.printf("%s | %s | WiFi %s\n", acStatus().c_str(), fanStatus().c_str(),
                          netIsConnected() ? WiFi.localIP().toString().c_str() : "disconnected");
            Serial.printf("Relays %s\n", relaysStatus().c_str());
            return;
        }
        if (line == "list")
        {
            for (size_t i = 0; i < kVirtualActionCount; i++)
                if (kVirtualActions[i].available())
                    Serial.println(kVirtualActions[i].name);
            for (const auto &c : recordedCodes())
                Serial.println(c.name);
            return;
        }

        String msg;
        bool unknown;
        if (runAction(line, msg, unknown))
            sinricReportState(); // keep the Alexa app in sync
        Serial.println(unknown ? msg + " (type 'list')" : msg);
    }
}

void consolePoll()
{
    while (Serial.available())
    {
        char ch = Serial.read();
        if (ch == '\r')
            continue;
        if (ch != '\n')
        {
            lineBuf += ch;
            continue;
        }
        String line = lineBuf;
        lineBuf = "";
        line.trim();
        if (!line.isEmpty())
            handleLine(line);
    }
}
