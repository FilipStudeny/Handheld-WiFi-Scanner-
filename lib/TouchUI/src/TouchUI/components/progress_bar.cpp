#include "TouchUI/components/progress_bar.h"
#include "TouchUI/components/layout.h"
#include "TouchUI/renderer/display.h"

namespace UI {
#pragma region Rendering

    // Draw progress inside the reserved area
    void DrawProgressBar(const Rect& area, int percent, uint16_t color, uint16_t background) {
        if (area.w <= 0 || area.h <= 0) {
            return;
        }
        const int filled = area.w * max(0, min(100, percent)) / 100;
        UI::Display().fillRect(area.x, area.y, area.w, area.h, background);
        if (filled > 0) {
            UI::Display().fillRect(area.x, area.y, filled, area.h, color);
        }
    }

    bool ProgressBar(Layout& layout, const String& title, const String& subtitle,
                     int percent, uint16_t color) {
        Rect area{};
        if (!layout.Reserve(35, area)) {
            return false;
        }
        const String key = "progress:" + String(title.length()) + ":" + title + subtitle + ":" +
                           String(percent) + ":" + String(color);
        layout.Custom(area, key, [area, title, subtitle, percent, color]() {
            UI::Display().fillRect(area.x, area.y, area.w, area.h, Colors::BG);
            label(FitSingleLine(title, area.w - 4, 1), area.x + 2, area.y, Colors::WHITE);
            label(FitSingleLine(subtitle, area.w - 4, 1), area.x + 2, area.y + 11, Colors::MUTED);
            DrawProgressBar({area.x + 2, area.y + 25, area.w - 4, 8}, percent, color);
        });
        return true;
    }

#pragma endregion Rendering

}
