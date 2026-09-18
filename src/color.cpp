#include "color.h"

namespace
{
    // Returned when the triple carries no usable chromaticity
    // (pure black, or a degenerate XYZ sum).
    constexpr int FALLBACK_MIREDS = 370;
}

int rgbToMireds(byte r, byte g, byte b)
{
    if (r == 0 && g == 0 && b == 0)
        return FALLBACK_MIREDS;

    float R = r / 255.0f;
    float G = g / 255.0f;
    float B = b / 255.0f;

    float X = R * 0.4124f + G * 0.3576f + B * 0.1805f;
    float Y = R * 0.2126f + G * 0.7152f + B * 0.0722f;
    float Z = R * 0.0193f + G * 0.1192f + B * 0.9505f;

    float sum = X + Y + Z;
    if (sum == 0)
        return FALLBACK_MIREDS;

    float x = X / sum;
    float y = Y / sum;

    // McCamy's approximation of correlated colour temperature.
    float n = (x - 0.3320f) / (0.1858f - y);
    float kelvin = (437.0f * n * n * n) + (3601.0f * n * n) + (6861.0f * n) + 5517.0f;

    kelvin = constrain(kelvin, 2000.0f, 6500.0f);

    return (int)(1000000.0f / kelvin);
}
