#include "sinric.h"

#include <Arduino.h>
#include <WiFi.h>

#include "ac_fan.h"
#include "config.h" // before the #if below: defines ALEXA_FAN_SPEED_RANGE

#include <SinricPro.h>
#include <SinricProWindowAC.h>
#if ALEXA_FAN_SPEED_RANGE
#include <SinricProFanUS.h>
using FanDevice = SinricProFanUS;
#else
#include <SinricProFan.h>
using FanDevice = SinricProFan;
#endif

namespace
{
    bool sinricEnabled = false;
    bool acEnabled = false;
    bool fanEnabled = false;

    // Last state Sinric knows about, so sinricReportState() only sends real changes.
    int lastAcPower = -1, lastAcTemp = -1, lastFanOn = -1, lastFanSpeed = -1;

    void markReported()
    {
        lastAcPower = acPower();
        lastAcTemp = acTemp();
        lastFanOn = fanIsOn();
        lastFanSpeed = fanSpeed();
    }

#if !ALEXA_FAN_SPEED_RANGE
    int speedToPercent(int speed) { return speed * 100 / FAN_SPEEDS; }
    int percentToSpeed(int pct) { return pct <= 0 ? 0 : constrain((pct * FAN_SPEEDS + 99) / 100, 1, FAN_SPEEDS); }
#endif

    // ---------- AC callbacks ----------

    bool onAcPower(const String &, bool &state)
    {
        const bool ok = acSetPower(state);
        markReported();
        return ok;
    }

    bool onAcTargetTemp(const String &, float &temp)
    {
        const bool ok = acSetTemp(lroundf(temp));
        temp = acTemp(); // tell Alexa what was actually set (after clamping)
        markReported();
        return ok;
    }

    bool onAcAdjustTemp(const String &, float &delta)
    {
        const bool ok = acSetTemp(acTemp() + lroundf(delta));
        delta = acTemp(); // Sinric expects the new absolute value back
        markReported();
        return ok;
    }

    bool onAcMode(const String &, String &mode)
    {
        bool ok;
        if (mode == "COOL" || mode == "AUTO")
        {
            ok = acSetCool(); // only cool is recorded/tested
            mode = "COOL";
        }
        else if (mode == "OFF")
        {
            ok = acSetPower(false);
        }
        else
        {
            Serial.printf("[SINRIC] AC mode %s not supported\n", mode.c_str());
            return false;
        }
        markReported();
        return ok;
    }

    // ---------- fan callbacks ----------

    bool onFanPower(const String &, bool &state)
    {
        const bool ok = fanSetPower(state);
        markReported();
        return ok;
    }

#if ALEXA_FAN_SPEED_RANGE
    bool onFanSpeed(const String &, int &speed)
    {
        const bool ok = fanSetSpeed(speed);
        speed = fanIsOn() ? fanSpeed() : 0;
        markReported();
        return ok;
    }

    bool onFanAdjustSpeed(const String &, int &delta)
    {
        const bool ok = fanSetSpeed(constrain(fanSpeed() + delta, 1, FAN_SPEEDS));
        delta = fanSpeed();
        markReported();
        return ok;
    }
#else
    bool onFanPercent(const String &, int &pct)
    {
        const bool ok = fanSetSpeed(percentToSpeed(pct));
        pct = fanIsOn() ? speedToPercent(fanSpeed()) : 0;
        markReported();
        return ok;
    }

    bool onFanAdjustPercent(const String &, int &delta)
    {
        const int target = constrain(speedToPercent(fanSpeed()) + delta, 1, 100);
        const bool ok = fanSetSpeed(percentToSpeed(target));
        delta = speedToPercent(fanSpeed());
        markReported();
        return ok;
    }
#endif
}

void sinricBegin()
{
    if (strlen(SINRIC_APP_KEY) == 0 || strlen(SINRIC_APP_SECRET) == 0)
    {
        Serial.println("[SINRIC] SINRIC_APP_KEY / SINRIC_APP_SECRET not set in .env - Sinric disabled");
        return;
    }

    if (strlen(SINRIC_AC_ID) && acAvailable())
    {
        SinricProWindowAC &ac = SinricPro[SINRIC_AC_ID];
        ac.onPowerState(onAcPower);
        ac.onTargetTemperature(onAcTargetTemp);
        ac.onAdjustTargetTemperature(onAcAdjustTemp);
        ac.onThermostatMode(onAcMode);
        acEnabled = true;
    }
    if (strlen(SINRIC_FAN_ID) && fanAvailable())
    {
        FanDevice &fan = SinricPro[SINRIC_FAN_ID];
        fan.onPowerState(onFanPower);
#if ALEXA_FAN_SPEED_RANGE
        fan.onRangeValue(onFanSpeed);
        fan.onAdjustRangeValue(onFanAdjustSpeed);
#else
        fan.onPowerLevel(onFanPercent);
        fan.onAdjustPowerLevel(onFanAdjustPercent);
#endif
        fanEnabled = true;
    }
    if (!acEnabled && !fanEnabled)
    {
        Serial.println("[SINRIC] no device IDs set (or codes missing) - Sinric disabled");
        return;
    }

    SinricPro.onConnected([]
                          {
        Serial.println("[SINRIC] connected");
        lastAcPower = lastAcTemp = lastFanOn = lastFanSpeed = -1; // force a full state report
        sinricReportState(); });
    SinricPro.onDisconnected([]
                             { Serial.println("[SINRIC] disconnected"); });
    SinricPro.restoreDeviceStates(false); // never replay old commands (= fire IR) at boot
    SinricPro.begin(SINRIC_APP_KEY, SINRIC_APP_SECRET);
    sinricEnabled = true;
    Serial.printf("[SINRIC] starting (AC %s, fan %s)\n", acEnabled ? "on" : "off", fanEnabled ? "on" : "off");
}

void sinricPoll()
{
    // No network: skip, so Sinric doesn't flood the log with DNS failures.
    if (sinricEnabled && WiFi.status() == WL_CONNECTED)
        SinricPro.handle();
}

void sinricReportState()
{
    if (!sinricEnabled || !SinricPro.isConnected())
        return;

    if (acEnabled)
    {
        SinricProWindowAC &ac = SinricPro[SINRIC_AC_ID];
        if (lastAcPower != (int)acPower())
            ac.sendPowerStateEvent(acPower());
        if (lastAcTemp != (int)acTemp())
            ac.sendTargetTemperatureEvent(acTemp());
    }
    if (fanEnabled)
    {
        FanDevice &fan = SinricPro[SINRIC_FAN_ID];
        if (lastFanOn != (int)fanIsOn())
            fan.sendPowerStateEvent(fanIsOn());
        if (lastFanSpeed != (int)fanSpeed())
        {
#if ALEXA_FAN_SPEED_RANGE
            fan.sendRangeValueEvent(fanSpeed());
#else
            fan.sendPowerLevelEvent(speedToPercent(fanSpeed()));
#endif
        }
    }
    markReported();
}
