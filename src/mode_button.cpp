#include "mode_button.h"

#include <Arduino.h>

#include "config.h"
#include "debounce.h"
#include "light.h"

namespace
{
    Debouncer button;
}

void modeButtonBegin()
{
    debouncerBegin(button, MODE_BUTTON_PIN, MODE_BUTTON_DEBOUNCE_MS);
}

void modeButtonPoll()
{
    if (!debouncerUpdate(button, millis()))
        return;

    // The level changed, so LOW here means a fresh press edge.
    if (button.stable == LOW)
        cycleLightMode();
}
