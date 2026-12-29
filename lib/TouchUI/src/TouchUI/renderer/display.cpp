#include "TouchUI/renderer/display.h"
#include <cstdlib>

namespace {
    Adafruit_GFX* activeDisplay = nullptr;
}

// Bind the display used by the UI library
void UI::Initialize(Adafruit_GFX& display) {
    activeDisplay = &display;
    display.setFont(nullptr);
    display.setTextWrap(false);
}

bool UI::IsInitialized() {
    return activeDisplay != nullptr;
}

Adafruit_GFX& UI::Display() {
    if (!activeDisplay) {
        std::abort();
    }
    return *activeDisplay;
}
