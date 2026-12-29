#pragma once

#include "TouchUI/core/types.h"

#pragma region Rendering

// Reusable progress bar component
namespace UI {
    class Layout;
    void DrawProgressBar(const Rect& area, int percent, uint16_t color,
                         uint16_t background = Colors::PANEL);
    bool ProgressBar(Layout& layout, const String& title, const String& subtitle,
                     int percent, uint16_t color);
}

#pragma endregion Rendering
