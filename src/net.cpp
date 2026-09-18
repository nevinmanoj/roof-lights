#include "net.h"

#include <Arduino.h>
#include <WiFi.h>

#include "config.h"

namespace
{
    // Injected as compile-time macros by load_env.py from .env
    constexpr const char *ssid = WIFI_SSID;
    constexpr const char *password = WIFI_PASSWORD;

    unsigned long lastWifiCheck = 0;
    bool wifiWasDisconnected = false;
}

void netStatusLedBegin()
{
    pinMode(WIFI_LED_PIN, OUTPUT);

    // LED SOLID ON during setup / initial connection attempt
    digitalWrite(WIFI_LED_PIN, HIGH);
}

void netWifiBegin()
{
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);
    WiFi.setAutoReconnect(true);
    WiFi.persistent(true);

    Serial.print("Connecting to Wi-Fi");
    if (WiFi.status() != WL_CONNECTED)
    {
        delay(1000);
        Serial.print("Waiting for connection...");
    }

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.println("\nWi-Fi Connected!");
        Serial.print("ESP32 IP: ");
        Serial.println(WiFi.localIP());
        digitalWrite(WIFI_LED_PIN, LOW); // LED OFF when connected
    }
    else
    {
        Serial.println("\nWi-Fi connection pending. Handing off to loop()...");
    }
}

void netWifiPoll()
{
    if (WiFi.status() != WL_CONNECTED)
    {
        // LED on when Wi-Fi not connected
        digitalWrite(WIFI_LED_PIN, HIGH);
        wifiWasDisconnected = true;

        if (millis() - lastWifiCheck > WIFI_RECONNECT_INTERVAL_MS)
        {
            lastWifiCheck = millis();
            Serial.println("[WIFI] Connection lost! Triggering reconnect...");
            WiFi.disconnect();
            delay(100);
            WiFi.begin(ssid, password);
        }
        return;
    }

    // Keep LED OFF when Wi-Fi is stable
    digitalWrite(WIFI_LED_PIN, LOW);
    if (wifiWasDisconnected)
    {
        wifiWasDisconnected = false;
        Serial.println("[WIFI] Reconnected!");
    }
}
