#pragma once

// =====================================================
//  Alexa via Sinric Pro (cloud) for the AC (power,
//  temperature, mode) and the fan (power, speed).
//  The lights and the AC display stay on fauxmoESP
//  (voice.cpp). Setup: see the Sender README in
//  ac-fan-controller/code/Sender.
// =====================================================

// Call once in setup(); Wi-Fi may still be connecting.
void sinricBegin();

// Services Sinric Pro; call every loop().
void sinricPoll();

// Pushes AC/fan state changed outside Alexa (serial console) to Sinric,
// so the Alexa app stays in sync.
void sinricReportState();
