#pragma once

// =====================================================
//  Alexa / Hue-emulation bridge (fauxmoESP).
//  Registers every light plus the floor lamp and routes
//  incoming state changes to the owning module.
// =====================================================
void voiceBegin();

// Services the fauxmo server; must run on every loop() iteration.
void voicePoll();
