#include "TouchUI/components/menu_grid.h"

#pragma region Rendering

// Arrange menu buttons into rows
bool UI::MenuGrid(Layout& layout, const std::vector<Layout::ButtonItem>& items,
                  int columns, int rowHeight) {
    if (columns <= 0 || rowHeight <= 0) {
        return false;
    }

    const size_t columnCount = static_cast<size_t>(columns);
    for (size_t firstButtonIndex = 0; firstButtonIndex < items.size(); firstButtonIndex += columnCount) {
        auto row = layout.Row(rowHeight);
        for (size_t index = firstButtonIndex; index < items.size() && index - firstButtonIndex < columnCount; ++index) {
            row.Add(items[index]);
        }
        if (!row.Build()) {
            return false;
        }
    }
    return true;
}

#pragma endregion Rendering
