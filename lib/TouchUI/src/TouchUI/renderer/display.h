#pragma once
#include <Adafruit_GFX.h>

// Shared display binding
namespace UI {
    void Initialize(Adafruit_GFX& display);
    bool IsInitialized();
    Adafruit_GFX& Display();
}
