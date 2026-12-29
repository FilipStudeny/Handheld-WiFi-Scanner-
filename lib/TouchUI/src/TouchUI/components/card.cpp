#include "TouchUI/components/card.h"
#include "TouchUI/components/layout.h"
#include "TouchUI/renderer/display.h"

namespace UI {
#pragma region Rendering

    // Render a card inside the current layout
    bool Card(Layout& layout, const String& title, const String& subtitle, Icon icon,
              uint16_t subtitleColor, Action onTap) {
        Rect area{};
        if (!layout.Reserve(44, area)) {
            return false;
        }
        const bool interactive = static_cast<bool>(onTap);
        const String key = "card:" + String(title.length()) + ":" + title + subtitle + ":" +
                           String(subtitleColor) + ":" + String(static_cast<int>(icon)) + ":" +
                           String(interactive) + ":" + String(Colors::Accent());
        layout.Custom(area, key, [area, title, subtitle, icon, subtitleColor, interactive]() {
            UI::Display().fillRect(area.x, area.y, area.w, area.h, Colors::BG);
            UI::Display().fillRoundRect(area.x, area.y, area.w, area.h, 4, Colors::PANEL);
            UI::Display().drawRoundRect(area.x, area.y, area.w, area.h, 4, Colors::Accent());
            const int offset = icon == Icon::None ? 8 : 28;
            const int width = max(0, area.w - offset - (interactive ? 20 : 6));
            if (icon != Icon::None) {
                DrawIcon(icon, {area.x + 8, area.y + 8}, 14, Colors::Accent());
            }
            label(FitSingleLine(title, width, 2), area.x + offset, area.y + 5, Colors::WHITE, 2);
            label(FitSingleLine(subtitle, width, 1), area.x + offset, area.y + 27, subtitleColor);
            if (interactive) {
                DrawIcon(Icon::Right, {area.x + area.w - 17, area.y + 16}, 12, Colors::MUTED);
            }
        }, std::move(onTap));
        return true;
    }

#pragma endregion Rendering

}
