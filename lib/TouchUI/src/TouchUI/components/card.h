#pragma once

#include "TouchUI/core/types.h"

#pragma region Rendering

// Reusable card component
namespace UI {
    class Layout;
    bool Card(Layout& layout, const String& title, const String& subtitle, Icon icon,
              uint16_t subtitleColor = Colors::WHITE, Action onTap = nullptr);
}

#pragma endregion Rendering
