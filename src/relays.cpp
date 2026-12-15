#include "relays.h"

#include <Wire.h>
#include <atomic>

#include "config.h"

namespace
{
    // Bit n = RLY(n+1); 1 = relay ON. Inverted on the way out (active-LOW inputs).
    std::atomic<uint8_t> wanted{0};
    std::atomic<bool> dirty{false};

    bool expanderOk = false;
    unsigned long lastWriteAt = 0;

    constexpr unsigned long RETRY_MS = 1000; // after a failed write

    bool writeExpander(uint8_t onMask)
    {
        Wire.beginTransmission(RELAY_EXPANDER_ADDR);
        Wire.write((uint8_t)~onMask); // LOW = relay ON
        return Wire.endTransmission() == 0;
    }

    bool validNumber(int number) { return number >= 1 && number <= RELAY_COUNT; }
}

void relaysBegin()
{
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN, 100000);

    Wire.beginTransmission(RELAY_EXPANDER_ADDR);
    expanderOk = Wire.endTransmission() == 0;
    Serial.printf("[RELAY] PCF8574 at 0x%02X %s\n", RELAY_EXPANDER_ADDR,
                  expanderOk ? "found" : "NOT found - check the expansion board cable (J16 -> J15)");
    if (!expanderOk)
        relaysScanBus();

    // First write comes from relaysPoll(), after every module has restored its relays.
    dirty = true;
}

void relaySet(int number, bool on)
{
    if (!validNumber(number))
        return;

    const uint8_t bit = 1u << (number - 1);
    const uint8_t before = on ? wanted.fetch_or(bit) : wanted.fetch_and((uint8_t)~bit);
    if (((before & bit) != 0) != on)
    {
        dirty = true;
        Serial.printf("[RELAY] %d -> %s\n", number, on ? "ON" : "OFF");
    }
}

bool relayGet(int number)
{
    return validNumber(number) && (wanted.load() & (1u << (number - 1)));
}

void relaysPoll()
{
    const unsigned long now = millis();

    // While the expander answers: write on every change, plus a periodic
    // resync. While it doesn't: retry only every RETRY_MS, so a missing
    // expander doesn't slow down the loop or flood the log.
    const bool due = expanderOk ? (dirty || now - lastWriteAt >= RELAY_RESYNC_MS)
                                : (now - lastWriteAt >= RETRY_MS);
    if (!due)
        return;

    dirty = false;
    lastWriteAt = now;
    const bool ok = writeExpander(wanted.load());

    if (ok != expanderOk)
        Serial.printf("[RELAY] expander %s\n", ok ? "responding again" : "not responding - retrying");
    expanderOk = ok;
    if (!ok)
        dirty = true;
}

String relaysStatus()
{
    String s;
    for (int n = 1; n <= RELAY_COUNT; n++)
    {
        if (n > 1)
            s += ' ';
        s += String(n) + (relayGet(n) ? ":on" : ":off");
    }
    if (!expanderOk)
        s += " (expander not responding)";
    return s;
}

void relaysScanBus()
{
    Serial.printf("[I2C] scanning SDA=%d SCL=%d ...\n", I2C_SDA_PIN, I2C_SCL_PIN);
    int found = 0;
    for (uint8_t addr = 0x08; addr <= 0x77; addr++)
    {
        Wire.beginTransmission(addr);
        if (Wire.endTransmission() == 0)
        {
            Serial.printf("[I2C]   device at 0x%02X%s\n", addr,
                          addr == RELAY_EXPANDER_ADDR ? " (expected expander)" : "");
            found++;
        }
    }
    if (found == 0)
        Serial.println("[I2C]   nothing answered - wiring, power or pull-ups");
}
