#pragma once

#include <Arduino.h>

// =====================================================
//  Colour conversion helpers.
//  Alexa sends CCT changes as an RGB triple, so we map
//  that back to the mired value the lights work in.
// =====================================================
int rgbToMireds(byte r, byte g, byte b);
