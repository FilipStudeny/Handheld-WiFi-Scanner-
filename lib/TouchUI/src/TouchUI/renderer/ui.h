#pragma once

#include "TouchUI/core/types.h"

#include <Arduino.h>
#include "TouchUI/components/touch_actions.h"
#include "TouchUI/core/text_utils.h"
#include "TouchUI/components/icons.h"

#pragma region Rendering

// Basic UI drawing functions
namespace UI {

    void label(const String& text, int x, int y, uint16_t color = Colors::WHITE, uint8_t size = 1,
               const TapBinding& onTap = {});

    ButtonContent MeasureButtonContent(const Rect& bounds, const String& text, uint8_t preferredSize,
                                       Icon icon = Icon::None);

    void button(const Rect& bounds, const String& text, uint16_t fill = Colors::PANEL, uint8_t size = 1,
                const TapBinding& onTap = {}, Icon icon = Icon::None);

    void crossed_button(const Point& position, int radius = 16, int crosshairLength = 25,
                        uint16_t circleColor = Colors::Accent(), uint16_t crosshairColor = Colors::WHITE);
}

#pragma endregion Rendering
