#pragma once

// =====================================================
//  Hardware + tuning constants for the whole firmware.
//  Pin numbers and timings live here; the light table
//  itself is in src/config.cpp.
// =====================================================

// --- Debounce timings ---
constexpr unsigned long SWITCH_DEBOUNCE_MS = 40;
constexpr unsigned long MODE_BUTTON_DEBOUNCE_MS = 40;

// --- Mode cycle button (momentary to GND, pull-up) ---
constexpr int MODE_BUTTON_PIN = 21;

// --- Floor lamp (single relay-driven on/off light) ---
constexpr const char *FLOOR_LAMP_NAME = "floor lamp";
constexpr int FLOOR_LAMP_RELAY_PIN = 19;
constexpr int FLOOR_LAMP_SWITCH_PIN = 18;

// --- Wi-Fi status LED + reconnect cadence ---
constexpr int WIFI_LED_PIN = 2;
constexpr unsigned long WIFI_RECONNECT_INTERVAL_MS = 30000;

// =====================================================
//  Colour temperature (mireds).
//  The thresholds decide which mode a ct value belongs
//  to; the presets are what each mode sets ct to.
//  applyLightSettings() and classifyMode() both read
//  these, so the two can no longer drift apart.
// =====================================================
constexpr int CT_COOL_THRESHOLD = 180;    // ct <  this  -> cool
constexpr int CT_NEUTRAL_THRESHOLD = 250; // ct <= this  -> neutral, else warm

constexpr int CT_COOL_PRESET = 150;
constexpr int CT_NEUTRAL_PRESET = 250;
constexpr int CT_WARM_PRESET = 370;

constexpr int LIGHT_DEFAULT_CT = CT_NEUTRAL_PRESET;
