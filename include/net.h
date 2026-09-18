#pragma once

// =====================================================
//  Wi-Fi connection and the status LED that tracks it.
//  LED is ON while disconnected, OFF once connected.
// =====================================================

// Puts the LED on solid for the duration of setup.
void netStatusLedBegin();

// Starts the station connection.
void netWifiBegin();

// Drives the LED and retries the connection; call once per loop().
void netWifiPoll();
