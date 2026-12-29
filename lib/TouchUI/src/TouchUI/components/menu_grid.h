#pragma once

#include "TouchUI/components/layout.h"

// Grid layout for menu buttons
namespace UI {
#pragma region Rendering
    bool MenuGrid(Layout& layout, const std::vector<Layout::ButtonItem>& items,
                  int columns, int rowHeight);
#pragma endregion Rendering
}
