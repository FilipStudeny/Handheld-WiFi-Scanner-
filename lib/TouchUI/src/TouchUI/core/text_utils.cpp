#include "TouchUI/detail/text.h"

#include "TouchUI/core/text_utils.h"
#include "TouchUI/renderer/ui.h"

#pragma region Text Measurement

// Trim text to fit the available width
String UI::FitText(const String& text, int width, uint8_t size) {
    if (!size) {
        return String();
    }
    const unsigned int characterCapacity = max(0, width / (6 * size));
    if (text.length() <= characterCapacity) {
        return text;
    }
    if (characterCapacity <= 3) {
        return text.substring(0, characterCapacity);
    }
    return text.substring(0, characterCapacity - 3) + Text::MSG_ELLIPSIS;
}

// Choose a text size that fits the button
uint8_t UI::FitButtonSize(const Rect& bounds, const String& text, uint8_t preferredTextSize) {
    uint8_t size = max(1, static_cast<int>(preferredTextSize));
    while (size > 1 && (8 * size > bounds.h - 2 ||
                        text.length() > static_cast<unsigned int>(max(0, (bounds.w - 4) / (6 * size))))) {
        --size;
    }
    return size;
}

#pragma endregion Text Measurement

#pragma region Text Formatting

String UI::FormatDisplayText(const String& text, unsigned int maxLength) {
    const bool needsEllipsis = text.length() > maxLength && maxLength > 3;
    const unsigned int visibleCount =
        needsEllipsis ? maxLength - 3 : (text.length() < maxLength ? text.length() : maxLength);
    String result;
    result.reserve(visibleCount + (needsEllipsis ? 3 : 0));
    for (unsigned int index = 0; index < visibleCount; ++index) {
        const unsigned char character = text[index];
        result += character >= 32 && character <= 126 ? static_cast<char>(character) : '?';
    }
    if (needsEllipsis) {
        result += Text::MSG_ELLIPSIS;
    }
    return result;
}

String UI::FitSingleLine(const String& text, int width, uint8_t size) {
    return size ? FormatDisplayText(text, max(0, width / (6 * size))) : String();
}

#pragma endregion Text Formatting

#pragma region Text Positioning

void UI::CenterLabel(const Rect& area, const String& text, int y, uint16_t color, uint8_t size) {
    const String fitted = UI::FitSingleLine(text, area.w, size);
    const int width = static_cast<int>(fitted.length()) * 6 * size;
    UI::label(fitted, area.x + (area.w - width) / 2, y, color, size);
}

#pragma endregion Text Positioning

#pragma region Time Formatting

String UI::FormatUptime(uint64_t seconds) {
    char text[32];
    snprintf(text, sizeof(text), Text::FORMAT_UPTIME,
             static_cast<unsigned long long>(seconds / 86400), static_cast<unsigned>(seconds / 3600 % 24),
             static_cast<unsigned>(seconds / 60 % 60), static_cast<unsigned>(seconds % 60));
    return String(text);
}

#pragma endregion Time Formatting
