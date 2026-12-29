#pragma once

#include <Arduino.h>
#include "TouchUI/core/types.h"

#pragma region Helpers

// Text measurement and formatting helpers
namespace UI {
    String FormatUptime(uint64_t seconds);

    String FitText(const String& text, int width, uint8_t size);
    String FitSingleLine(const String& text, int width, uint8_t size = 1);
    uint8_t FitButtonSize(const Rect& bounds, const String& text, uint8_t preferredTextSize);

    void CenterLabel(const Rect& area, const String& text, int y, uint16_t color, uint8_t size = 1);

    String FormatDisplayText(const String& text, unsigned int maxLength);
}

#pragma endregion Helpers
