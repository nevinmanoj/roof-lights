#include "net.h"

#include <Arduino.h>
#include <WiFi.h>

#include "config.h"

namespace
{
    // Injected as compile-time macros by load_env.py from .env
    constexpr const char *ssid = WIFI_SSID;
    constexpr const char *password = WIFI_PASSWORD;

    bool wifiConnected = false;
    bool attemptPending = false; // a WiFi.begin() is in progress
    unsigned failedAttempts = 0;
    unsigned long nextAttemptAt = 0;
    volatile uint8_t lastDisconnectReason = 0;

    const char *reasonText(uint8_t r)
    {
        switch (r)
        {
        case 0:
            return "no response (timed out)";
        case WIFI_REASON_NO_AP_FOUND:
            return "network not found (ESP32 only sees 2.4 GHz)";
        case WIFI_REASON_AUTH_FAIL:
        case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
        case WIFI_REASON_HANDSHAKE_TIMEOUT:
            return "wrong password / auth failed";
        case WIFI_REASON_ASSOC_FAIL:
            return "association failed";
        case WIFI_REASON_BEACON_TIMEOUT:
            return "signal lost";
        case WIFI_REASON_TIMEOUT:
            return "router timed out the join (retrying)";
        default:
            return "see esp_wifi_types.h";
        }
    }

    bool timeReached(unsigned long t) { return (long)(millis() - t) >= 0; }

    void beginAttempt()
    {
        Serial.printf("[WIFI] Connecting to %s (attempt %u)...\n", ssid, failedAttempts + 1);
        lastDisconnectReason = 0;
        WiFi.disconnect();
        delay(100); // let the driver finish disconnecting before starting again
        WiFi.begin(ssid, password);
        attemptPending = true;
        nextAttemptAt = millis() + WIFI_ATTEMPT_MS;
    }
}

void netStatusLedBegin()
{
    pinMode(WIFI_LED_PIN, OUTPUT);

    // LED SOLID ON during setup / initial connection attempt
    digitalWrite(WIFI_LED_PIN, HIGH);
}

void netWifiBegin()
{
    WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info)
                 { lastDisconnectReason = info.wifi_sta_disconnected.reason; },
                 ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(WIFI_HOSTNAME);
    WiFi.setAutoReconnect(true);
    beginAttempt();
}

void netWifiPoll()
{
    if (WiFi.status() == WL_CONNECTED)
    {
        if (!wifiConnected)
        {
            wifiConnected = true;
            digitalWrite(WIFI_LED_PIN, LOW); // LED OFF when connected
            attemptPending = false;
            failedAttempts = 0;
            Serial.printf("[WIFI] Connected: %s  %d dBm\n", WiFi.localIP().toString().c_str(), WiFi.RSSI());
        }
        return;
    }

    if (wifiConnected) // just dropped
    {
        wifiConnected = false;
        digitalWrite(WIFI_LED_PIN, HIGH); // LED ON when disconnected
        nextAttemptAt = millis() + WIFI_DROP_GRACE_MS; // let auto-reconnect handle short blips
        Serial.println("[WIFI] Connection lost - reconnecting...");
    }

    if (!timeReached(nextAttemptAt))
        return;

    if (attemptPending) // the previous attempt timed out
    {
        failedAttempts++;
        Serial.printf("[WIFI] Attempt %u failed: reason %u - %s\n", failedAttempts, lastDisconnectReason,
                      reasonText(lastDisconnectReason));
        if (failedAttempts % WIFI_SCAN_EVERY_ATTEMPTS == 1) // 1st, 5th, 9th ... failure
        {
            WiFi.disconnect();
            netScanReport();
        }
    }
    beginAttempt();
}

bool netIsConnected() { return wifiConnected; }

void netScanReport()
{
    Serial.println("[WIFI] Scanning (ESP32 sees 2.4 GHz only)...");
    const int n = WiFi.scanNetworks();
    bool found = false;
    for (int i = 0; i < n; i++)
    {
        Serial.printf("  %-32s ch %2d  %4d dBm\n", WiFi.SSID(i).c_str(), WiFi.channel(i), WiFi.RSSI(i));
        if (WiFi.SSID(i) == ssid)
            found = true;
    }
    if (n <= 0)
        Serial.println("  (none)");
    if (found)
        Serial.printf("'%s' is visible on 2.4 GHz - check the password.\n", ssid);
    else
        Serial.printf("'%s' is NOT visible on 2.4 GHz - enable the router's 2.4 GHz band.\n", ssid);
    WiFi.scanDelete();
}
