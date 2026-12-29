#include "TouchUI/components/icons.h"
#include "TouchUI/detail/icon_assets.h"
#include "TouchUI/renderer/display.h"

#pragma region Rendering

// Draw the selected bitmap icon at the requested size
void UI::DrawIcon(Icon icon, const Point& position, int pixelSize, uint16_t color) {
    const int glyphIndex = static_cast<int>(icon) - 1;
    if (glyphIndex < 0 || glyphIndex >= IconAssets::GLYPH_COUNT || pixelSize <= 0) {
        return;
    }

    for (int y = 0; y < pixelSize; ++y) {
        const uint16_t row = IconAssets::GLYPHS[glyphIndex][y * IconAssets::GLYPH_SIZE / pixelSize];
        int runStart = -1;
        for (int x = 0; x <= pixelSize; ++x) {
            const bool lit = x < pixelSize && (row & (1u << (x * IconAssets::GLYPH_SIZE / pixelSize)));
            if (lit && runStart < 0) {
                runStart = x;
            }
            if (!lit && runStart >= 0) {
                UI::Display().drawFastHLine(position.x + runStart, position.y + y, x - runStart, color);
                runStart = -1;
            }
        }
    }
}

#pragma endregion Rendering
