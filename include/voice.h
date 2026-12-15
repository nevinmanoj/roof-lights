#pragma once

// =====================================================
//  Alexa / Hue-emulation bridge (fauxmoESP).
//  Registers every light and the AC display button, and
//  routes incoming state changes to the owning module. The AC and fan themselves are on
//  Sinric Pro (sinric.*).
// =====================================================
void voiceBegin();

// Services the fauxmo server; must run on every loop() iteration.
void voicePoll();
