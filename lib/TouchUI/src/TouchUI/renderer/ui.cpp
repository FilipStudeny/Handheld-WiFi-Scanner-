#include "TouchUI/renderer/ui.h"
#include "TouchUI/renderer/display.h"

#pragma region Label

void UI::label(const String& text, int x, int y, uint16_t color, uint8_t size, const TapBinding& onTap) {
    UI::Display().setTextWrap(false);
    UI::Display().setTextSize(size);
    UI::Display().setTextColor(color);
    UI::Display().setCursor(x, y);
    UI::Display().print(text);

    onTap.Register({x, y, static_cast<int>(text.length()) * 6 * size, 8 * size});
}

#pragma endregion Label

#pragma region Button

namespace {
    uint16_t ButtonForeground(uint16_t fill) {
        const unsigned red = ((fill >> 11) & 31u) * 255u / 31u;
        const unsigned green = ((fill >> 5) & 63u) * 255u / 63u;
        const unsigned blue = (fill & 31u) * 255u / 31u;
        const unsigned brightness = (red * 299u + green * 587u + blue * 114u) / 1000u;
        return brightness >= 125u ? UI::Colors::DARK_TEXT : UI::Colors::WHITE;
    }
}

// Measure the text and optional icon
UI::ButtonContent UI::MeasureButtonContent(const Rect& bounds, const String& text, uint8_t preferredSize,
                                           Icon icon) {
    const uint8_t textSize = FitButtonSize(bounds, text, preferredSize);
    const String fittedText = FitSingleLine(text, bounds.w - 4, textSize);
    const int textWidth = static_cast<int>(fittedText.length()) * 6 * textSize;
    const int iconGap = fittedText.length() ? 3 : 0;

    if (icon != Icon::None && fittedText == text) {
        if (bounds.h >= 36 && textWidth + iconGap + 16 <= bounds.w - 4) {
            return {fittedText, textSize, icon, 16};
        }
        if (bounds.h >= 14 && textWidth + iconGap + 12 <= bounds.w - 4) {
            return {fittedText, textSize, icon, 12};
        }
    }
    return {fittedText, textSize, Icon::None, 0};
}

// Draw the button and register its tap action
void UI::button(const Rect& bounds, const String& text, uint16_t fill, uint8_t size, const TapBinding& onTap,
                Icon icon) {
    if (bounds.w <= 0 || bounds.h <= 0) {
        return;
    }
    const int radius = min(3, min(bounds.w, bounds.h) / 2);
    const ButtonContent content = MeasureButtonContent(bounds, text, size, icon);

    UI::Display().fillRoundRect(bounds.x, bounds.y, bounds.w, bounds.h, radius, fill);
    const uint16_t foreground = ButtonForeground(fill);
    const uint16_t border = fill == Colors::PANEL ? Colors::BORDER : fill;
    UI::Display().drawRoundRect(bounds.x, bounds.y, bounds.w, bounds.h, radius, border);

    const int textWidth = static_cast<int>(content.text.length()) * 6 * content.textSize;
    const int textHeight = 8 * content.textSize;
    const int iconGap = content.iconSize && content.text.length() ? 3 : 0;
    const int contentWidth = content.iconSize + iconGap + textWidth;
    const int contentX = bounds.x + max(2, (bounds.w - contentWidth) / 2);
    if (content.iconSize) {
        DrawIcon(content.icon, {contentX, bounds.y + (bounds.h - content.iconSize) / 2}, content.iconSize,
                 fill == Colors::PANEL ? Colors::Accent() : foreground);
    }
    if (bounds.h >= textHeight + 2 && content.text.length()) {
        label(content.text, contentX + content.iconSize + iconGap,
              bounds.y + max(1, (bounds.h - textHeight) / 2), foreground, content.textSize);
    }

    onTap.Register(bounds);
}

#pragma endregion Button

#pragma region Crosshair

void UI::crossed_button(const Point& position, int radius, int crosshairLength, uint16_t circleColor,
                        uint16_t crosshairColor) {
    const int offset = crosshairLength / 2;

    UI::Display().drawCircle(position.x, position.y, radius, circleColor);

    UI::Display().drawFastHLine(position.x - offset, position.y, crosshairLength, crosshairColor);

    UI::Display().drawFastVLine(position.x, position.y - offset, crosshairLength, crosshairColor);
}

#pragma endregion Crosshair
