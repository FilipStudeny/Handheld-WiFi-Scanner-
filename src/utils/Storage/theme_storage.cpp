#include "utils/Storage/theme_storage.h"
#include "TouchUI/core/colors.h"
#include <Preferences.h>

namespace {
    constexpr const char* STORAGE_NAMESPACE = "ui_theme";
    constexpr const char* COLOR_KEY = "accent";

    bool IsSupportedColor(uint16_t color) {
        return color == UI::Colors::BLUE || color == UI::Colors::GREEN || color == UI::Colors::RED;
    }
}

// Load the saved accent color
void ThemeStorage::LoadColorTheme() {
    Preferences storage;
    if (!storage.begin(STORAGE_NAMESPACE, true)) {
        return;
    }
    const uint16_t color = storage.getUShort(COLOR_KEY, UI::Colors::BLUE);
    storage.end();
    if (IsSupportedColor(color)) {
        UI::Colors::Accent() = color;
    }
}

// Store the selected accent color
bool ThemeStorage::SaveColorTheme(uint16_t color) {
    if (!IsSupportedColor(color)) {
        return false;
    }
    Preferences storage;
    if (!storage.begin(STORAGE_NAMESPACE, false)) {
        return false;
    }
    const bool saved = storage.putUShort(COLOR_KEY, color) == sizeof(color);
    storage.end();
    return saved;
}
