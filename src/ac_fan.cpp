#include "ac_fan.h"

#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <IRutils.h>
#include <Preferences.h>
#include <ir_Daikin.h>
#include <string.h>

#include "codes.h" // included only here: one copy of the table
#include "config.h"
#include "relays.h"

namespace
{
    constexpr uint16_t RAW_FREQ_KHZ = 38; // TSOP1838 carrier; the Reader can't measure it

    // Fan "off": send a speed code first (turns the fan on whatever state it was in), wait, then
    // toggle power. That makes off reliable even if someone used the real remote.
    constexpr uint32_t FAN_OFF_SETTLE_MS = 800;
    const char *const FAN_SPEED_CODES[FAN_SPEEDS] = {"fan_speed_1", "fan_speed_2", "fan_speed_3",
                                                     "fan_speed_4", "fan_speed_5", "fan_speed_max"};
    const char *const FAN_POWER_CODE = "fan_power";
    const char *const AC_DISPLAY_CODE = "ac_display";

    // Own namespace, separate from storage.cpp's "cct_lights", so the keys
    // saved by the Sender prototype are not mixed into the light settings.
    constexpr const char *PREFS_NAMESPACE = "acfan";

    IRsend irsend(IR_LED_PIN); // non-inverted: GPIO high = transistor on = LEDs on
    Preferences prefs;

    // Last AC state sent (or about to be). Only used to edit state bytes; frames go out through irsend.
    IRDaikin216 acState(IR_LED_PIN);
    bool acKnown = false;

    bool fanOn = false;
    uint8_t fanSpd = 1;

    // =====================================================
    //  Mains power relay in front of the AC / the fan.
    //  ON:  relay on, wait onDelayMs (the unit boots), then
    //       the IR command goes out from acFanPoll().
    //  OFF: IR off command first, relay off offDelayMs later.
    //  Neither wait blocks loop(): lights, switches and
    //  Alexa keep working meanwhile.
    // =====================================================
    struct PowerRelay
    {
        const char *name;
        int relay;
        unsigned long onDelayMs;
        unsigned long offDelayMs;

        bool irPending;           // relay just switched on, IR waits until irDueAt
        unsigned long irDueAt;
        bool offPending;          // IR off sent, relay goes off at offAt
        unsigned long offAt;
    };

    PowerRelay acPower_ = {"AC", AC_RELAY, AC_POWER_ON_DELAY_MS, AC_POWER_OFF_DELAY_MS, false, 0, false, 0};
    PowerRelay fanPower_ = {"fan", FAN_RELAY, FAN_POWER_ON_DELAY_MS, FAN_POWER_OFF_DELAY_MS, false, 0, false, 0};

    bool timeReached(unsigned long t) { return (long)(millis() - t) >= 0; }

    // Before an IR command that needs the unit powered. Returns true if the IR can go out now.
    // Returns false if the unit is still powering up: the relay is (now) on and the caller's
    // command - the latest state - is sent by acFanPoll() when the wait is over.
    bool powerUpFor(PowerRelay &p)
    {
        p.offPending = false; // a pending power-down is cancelled; the relay is still on
        if (p.irPending)
            return false;
        if (relayGet(p.relay))
            return true;

        relaySet(p.relay, true);
        p.irPending = true;
        p.irDueAt = millis() + p.onDelayMs;
        Serial.printf("[%s] relay on, IR in %lu ms\n", p.name, p.onDelayMs);
        return false;
    }

    // Before an IR "off". Returns true if the IR off must be sent (then call powerDownLater()).
    // Returns false if the unit was not running: never powered, or still waiting for its IR "on"
    // (then that IR is dropped and the relay goes off at once).
    bool needsIrOff(PowerRelay &p)
    {
        if (p.irPending)
        {
            p.irPending = false;
            relaySet(p.relay, false);
            Serial.printf("[%s] cancelled before IR on, relay off\n", p.name);
            return false;
        }
        return relayGet(p.relay);
    }

    void powerDownLater(PowerRelay &p)
    {
        p.offPending = true;
        p.offAt = millis() + p.offDelayMs;
        Serial.printf("[%s] relay off in %lu ms\n", p.name, p.offDelayMs);
    }

    const IrCode *findCode(const String &name)
    {
        for (const auto &c : kCodes)
            if (name.equals(c.name))
                return &c;
        return nullptr;
    }

    int fanSpeedIndex(const char *name) // 1..FAN_SPEEDS, or 0 if not a speed code
    {
        for (int i = 0; i < FAN_SPEEDS; i++)
            if (strcmp(name, FAN_SPEED_CODES[i]) == 0)
                return i + 1;
        return 0;
    }

    // ---------- sending ----------

    // The status LED also shows Wi-Fi state (net.cpp), so invert it during a send and restore after.
    bool ledBeforeSend = false;
    void sendLedStart()
    {
        ledBeforeSend = digitalRead(WIFI_LED_PIN);
        digitalWrite(WIFI_LED_PIN, !ledBeforeSend);
    }
    void sendLedEnd() { digitalWrite(WIFI_LED_PIN, ledBeforeSend); }

    // Sends one recorded code as-is. State tracking is up to the caller.
    bool sendCode(const IrCode &c)
    {
        sendLedStart();
        bool ok;
        if (c.protocol == decode_type_t::UNKNOWN)
        {
            irsend.sendRaw(c.raw.data(), c.raw.size(), RAW_FREQ_KHZ);
            ok = !c.raw.empty();
        }
        else if (hasACState(c.protocol))
        {
            ok = irsend.send(c.protocol, c.state.data(), c.state.size());
        }
        else
        {
            ok = irsend.send(c.protocol, c.value, c.bits);
        }
        sendLedEnd();
        Serial.printf("[IR] send %s (%s): %s\n", c.name, typeToString(c.protocol).c_str(), ok ? "ok" : "FAILED");
        return ok;
    }

    bool sendNamed(const char *name)
    {
        const IrCode *c = findCode(name);
        return c && sendCode(*c);
    }

    // ---------- AC ----------

    bool sendAcState()
    {
        uint8_t *raw = acState.getRaw(); // recomputes checksum
        sendLedStart();
        const bool ok = irsend.send(decode_type_t::DAIKIN216, raw, kDaikin216StateLength);
        sendLedEnd();
        Serial.printf("[IR] send AC state %s: %s\n", acStatus().c_str(), ok ? "ok" : "FAILED");
        return ok;
    }

    // Applies acState: saves it, then drives the relay + IR per the power sequence.
    bool acCommit()
    {
        if (!acKnown)
            return false;
        prefs.putBytes("daikin216", acState.getRaw(), kDaikin216StateLength);

        if (acState.getPower())
            return powerUpFor(acPower_) ? sendAcState() : true;

        if (!needsIrOff(acPower_))
            return true; // not running: nothing to switch off
        const bool ok = sendAcState();
        powerDownLater(acPower_);
        return ok;
    }

    // ---------- fan ----------

    void setFanOn(bool on)
    {
        if (fanOn != on)
        {
            fanOn = on;
            prefs.putBool("fanon", fanOn);
        }
    }

    void setFanSpd(uint8_t s)
    {
        if (fanSpd != s)
        {
            fanSpd = s;
            prefs.putUChar("fanspd", fanSpd);
        }
    }

    // ---------- virtual actions (serial console) ----------

    bool acStep(int delta, String &msg)
    {
        const int target = constrain((int)acTemp() + delta, AC_MIN_TEMP, AC_MAX_TEMP);
        const bool ok = acSetTemp(target);
        msg = ok ? acStatus() : String("send failed");
        if (ok && (target == AC_MIN_TEMP || target == AC_MAX_TEMP))
            msg += " (limit)";
        return ok;
    }

    bool fanResult(bool ok, String &msg)
    {
        msg = ok ? fanStatus() : String("send failed");
        return ok;
    }

    // ---------- startup ----------

    // AC template (mode, fan, swing, ...) = the first powered-on Daikin code in codes.h. Only power and
    // temp come back from flash, so a fan/swing change in codes.h takes effect on the next flash instead
    // of being overridden by an old saved frame.
    void loadAcState()
    {
        for (const auto &c : kCodes)
        {
            if (c.protocol != decode_type_t::DAIKIN216 || c.state.size() != kDaikin216StateLength)
                continue;
            acState.setRaw(c.state.data());
            acKnown = true;
            if (acState.getPower())
                break; // prefer an "on" state as the template
        }
        if (!acKnown)
            return;

        uint8_t buf[kDaikin216StateLength];
        if (prefs.getBytes("daikin216", buf, sizeof buf) == sizeof buf && IRDaikin216::validChecksum(buf))
        {
            IRDaikin216 saved(IR_LED_PIN); // only decodes the bytes; never sends
            saved.setRaw(buf);
            acState.setPower(saved.getPower());
            acState.setTemp(saved.getTemp());
        }
        Serial.printf("[IR] Restored %s\n", acStatus().c_str());
    }
}

const std::vector<IrCode> &recordedCodes() { return kCodes; }

// ---------- AC ----------

bool acAvailable() { return acKnown; }
bool acPower() { return acKnown && acState.getPower(); }
uint8_t acTemp() { return acState.getTemp(); }

bool acSetPower(bool on)
{
    if (!acKnown)
        return false;
    acState.setPower(on);
    return acCommit();
}

bool acSetTemp(int temp)
{
    if (!acKnown)
        return false;
    acState.setTemp(constrain(temp, AC_MIN_TEMP, AC_MAX_TEMP));
    acState.setPower(true);
    return acCommit();
}

bool acSetCool()
{
    if (!acKnown)
        return false;
    acState.setMode(kDaikinCool);
    acState.setPower(true);
    return acCommit();
}

String acStatus()
{
    if (!acKnown)
        return "";
    String s = "AC " + String(acState.getTemp()) + "\xC2\xB0" "C " + (acState.getPower() ? "on" : "off");
    if (acPower_.irPending)
        s += " (powering up)";
    else if (acPower_.offPending)
        s += " (powering down)";
    return s;
}

bool acDisplayAvailable() { return findCode(AC_DISPLAY_CODE) != nullptr; }
bool acDisplayToggle() { return sendNamed(AC_DISPLAY_CODE); }

// ---------- fan ----------

bool fanAvailable()
{
    if (!findCode(FAN_POWER_CODE))
        return false;
    for (auto n : FAN_SPEED_CODES)
        if (!findCode(n))
            return false;
    return true;
}
bool fanIsOn() { return fanOn; }
uint8_t fanSpeed() { return fanSpd; }

bool fanSetSpeed(int speed)
{
    if (speed <= 0)
        return fanSetPower(false);
    if (!fanAvailable())
        return false;
    setFanSpd(constrain(speed, 1, FAN_SPEEDS));
    setFanOn(true); // speed buttons turn the fan on
    if (!powerUpFor(fanPower_))
        return true; // acFanPoll() sends the speed once the fan has power
    return sendNamed(FAN_SPEED_CODES[fanSpd - 1]);
}

bool fanSetPower(bool on)
{
    if (!fanAvailable())
        return false;
    if (on)
        return fanSetSpeed(fanSpd);

    if (!needsIrOff(fanPower_))
    {
        setFanOn(false);
        return true;
    }
    if (!sendNamed(FAN_SPEED_CODES[fanSpd - 1])) // now definitely on
        return false;
    delay(FAN_OFF_SETTLE_MS);
    if (!sendNamed(FAN_POWER_CODE))
        return false;
    setFanOn(false);
    powerDownLater(fanPower_);
    return true;
}

String fanStatus()
{
    if (!fanAvailable())
        return "";
    String s = fanOn ? "Fan speed " + String(fanSpd) : String("Fan off");
    if (fanPower_.irPending)
        s += " (powering up)";
    else if (fanPower_.offPending)
        s += " (powering down)";
    return s;
}

// ---------- serial console ----------

const VirtualAction kVirtualActions[] = {
    {"ac_temp_down", acAvailable, [](String &m) { return acStep(-1, m); }},
    {"ac_temp_up", acAvailable, [](String &m) { return acStep(+1, m); }},
    {"fan_on", fanAvailable, [](String &m) { return fanResult(fanSetPower(true), m); }},
    {"fan_off", fanAvailable, [](String &m) { return fanResult(fanSetPower(false), m); }},
};
const size_t kVirtualActionCount = sizeof(kVirtualActions) / sizeof(kVirtualActions[0]);

bool runAction(const String &name, String &msg, bool &unknown)
{
    unknown = false;
    for (const auto &v : kVirtualActions)
        if (name.equals(v.name) && v.available())
            return v.run(msg);

    const IrCode *c = findCode(name);
    if (!c)
    {
        unknown = true;
        msg = "unknown code: " + name;
        return false;
    }

    // AC and fan codes go through the same power sequence as Alexa,
    // so the relays and the tracked state stay right.
    bool ok;
    if (c->protocol == decode_type_t::DAIKIN216 && c->state.size() == kDaikin216StateLength)
    {
        acState.setRaw(c->state.data()); // this frame becomes the new AC template
        acKnown = true;
        ok = acCommit();
        msg = ok ? name + " - " + acStatus() : "send failed: " + name;
    }
    else if (int s = fanSpeedIndex(c->name))
    {
        ok = fanSetSpeed(s);
        msg = ok ? name + " - " + fanStatus() : "send failed: " + name;
    }
    else if (name == FAN_POWER_CODE)
    {
        ok = fanSetPower(!fanOn); // a toggle, like the remote
        msg = ok ? name + " - " + fanStatus() : "send failed: " + name;
    }
    else
    {
        ok = sendCode(*c);
        msg = ok ? "sent " + name : "send failed: " + name;
    }
    return ok;
}

// ---------- loop ----------

void acFanPoll()
{
    if (acPower_.irPending && timeReached(acPower_.irDueAt))
    {
        acPower_.irPending = false;
        if (acState.getPower())
            sendAcState();
    }
    if (acPower_.offPending && timeReached(acPower_.offAt))
    {
        acPower_.offPending = false;
        relaySet(acPower_.relay, false);
    }

    if (fanPower_.irPending && timeReached(fanPower_.irDueAt))
    {
        fanPower_.irPending = false;
        if (fanOn)
            sendNamed(FAN_SPEED_CODES[fanSpd - 1]);
    }
    if (fanPower_.offPending && timeReached(fanPower_.offAt))
    {
        fanPower_.offPending = false;
        relaySet(fanPower_.relay, false);
    }
}

void acFanBegin()
{
    irsend.begin();
    prefs.begin(PREFS_NAMESPACE, false);
    loadAcState();
    fanSpd = constrain(prefs.getUChar("fanspd", 1), 1, FAN_SPEEDS);
    fanOn = fanAvailable() && prefs.getBool("fanon", false);

    // Power relays follow the saved state. No IR at boot: after a power cut
    // the units resume on their own; after an ESP32 reset the relays never
    // dropped (see relays.h).
    relaySet(AC_RELAY, acPower());
    relaySet(FAN_RELAY, fanOn);

    Serial.printf("[IR] %u recorded codes, fan %s, AC %s\n", (unsigned)kCodes.size(),
                  fanAvailable() ? "ready" : "codes missing", acKnown ? "ready" : "codes missing");
}
