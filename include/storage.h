#pragma once

// =====================================================
//  Non-volatile state, backed by Preferences.
//  All keys live in the "cct_lights" namespace; nothing
//  outside this module needs to know the key layout.
// =====================================================
void storageSaveLight(int idx, bool state, int ct);
void storageLoadLight(int idx, bool &state, int &ct);

void storageSaveFloorLamp(bool state);
bool storageLoadFloorLamp();
