#pragma once

#include <Arduino.h>

// =====================================================
//  Relay outputs on the PCF8574A I/O expander (see the
//  relay section in config.h). Relays are numbered
//  1..RELAY_COUNT like RLY1..RLY8 on the schematic.
//
//  relaySet() only updates a shadow copy (safe from any
//  task, including fauxmo's async TCP callback); the
//  I2C write happens in relaysPoll() on the loop task.
//  So at boot every module restores its relays first and
//  they all go out in one write: a firmware reset never
//  drops a relay that should stay on (the expander keeps
//  its outputs while the ESP32 restarts).
// =====================================================

// Starts I2C and checks the expander is there. Writes nothing.
void relaysBegin();

// 1..RELAY_COUNT; anything else is ignored.
void relaySet(int number, bool on);
bool relayGet(int number);

// Writes pending changes, and every RELAY_RESYNC_MS rewrites all outputs.
// Call once per loop().
void relaysPoll();

// e.g. "1:on 2:off ..." for the serial console.
String relaysStatus();

// Debug: probes every I2C address and prints the ones that answer.
// Loop task only (shares the bus with relaysPoll()).
void relaysScanBus();
