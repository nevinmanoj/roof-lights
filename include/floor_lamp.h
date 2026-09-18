#pragma once

// =====================================================
//  Floor lamp: single relay-driven on/off light, no CT /
//  dimming. Kept independent of the CCT lights so it
//  never enters the CT cycling vote in cycleLightMode().
//  Relay is active-HIGH: HIGH = energized/ON, LOW = OFF.
//  Just one unit - plain state, no struct/array needed.
// =====================================================

// Pin setup, restore of saved state, and switch baselining.
void floorLampBegin();

// Drives the relay, then persists - use for external (Alexa) changes.
void floorLampSetState(bool on);

// Polls the wall switch; call once per loop().
void floorLampPollSwitch();
