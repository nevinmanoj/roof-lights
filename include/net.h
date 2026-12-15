#pragma once

// =====================================================
//  Wi-Fi connection and the status LED that tracks it.
//  LED is ON while disconnected, OFF once connected.
//  Nothing waits for Wi-Fi: netWifiPoll() retries in
//  loop() and never reboots (that would drop the lights).
// =====================================================

// Puts the LED on solid until the first connection.
void netStatusLedBegin();

// Starts the first connection attempt and returns immediately.
void netWifiBegin();

// Drives the LED, logs changes and retries; call once per loop().
void netWifiPoll();

bool netIsConnected();

// Prints the visible 2.4 GHz networks and whether ours is among them.
void netScanReport();
