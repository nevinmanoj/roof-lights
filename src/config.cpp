#include "light.h"

#include "config.h"

// =====================================================
//  Add / remove lights here only.
//  Each light needs: name, warm pin, cool pin, switch pin,
//  power relay (RLY number on the expander, 0 = none).
//  The trailing two fields are the boot defaults for
//  state and ct, both overwritten by saved settings.
//
//  Ganged switches: lights 1+2 share switch pin 35 and
//  lights 3+4 share pin 34 - one wall switch drives both
//  lights of the pair, which is the intended wiring.
//  Repeating the pin in the table is what expresses that;
//  each light keeps its own debouncer and simply reaches
//  the same conclusion from the same pin.
//
//  WARNING: GPIO 34-39 are input-only and have NO internal
//  pull-up, so the INPUT_PULLUP in debouncerBegin() is a
//  no-op on pins 34 and 35. Those two switches rely on the
//  external 10k pull-ups on the controller board (R25/R26).
//  Move a switch to another input-only pin and it will
//  float unless you add a pull-up to match.
// =====================================================
Light lights[] = {
    {"Wipro 1", 13, 22, 35, 1, false, LIGHT_DEFAULT_CT},
    {"Wipro 2", 27, 26, 35, 2, false, LIGHT_DEFAULT_CT},
    {"Wipro 3", 25, 33, 34, 3, false, LIGHT_DEFAULT_CT},
    {"Wipro 4", 32, 23, 34, 4, false, LIGHT_DEFAULT_CT},
};

extern const int NUM_LIGHTS = sizeof(lights) / sizeof(lights[0]);
