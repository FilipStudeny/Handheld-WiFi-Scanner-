#include "pages/Settings/settings_page.h"
#include "hardware/Devices/Devices.h"
#include "constants.h"
#include "utils/Storage/theme_storage.h"

#include "app/navigation/navigation.h"
#include "TouchUI/components/layout.h"
#include "pages/Calibration/calibration_page.h"

#pragma region Actions

// Apply and save the selected accent color
void SettingsPage::ChangeTheme(uint16_t color) {
    if (Colors::Accent() == color && isThemeSaved) {
        return;
    }
    isThemeSaved = ThemeStorage::SaveColorTheme(color);
    Colors::Accent() = color;
    navigation.Repaint();
}

// Start touchscreen calibration
void SettingsPage::Calibrate() {

    Calibration::Reset();
    navigation.Repaint();
}

#pragma endregion Actions

#pragma region Rendering

void SettingsPage::Render(Layout& layout) {
    layout.Label(Messages::Settings::MSG_INTERFACE_COLOR, Colors::MUTED);
    if (!isThemeSaved) {
        layout.Label(Messages::Settings::MSG_THEME_NOT_SAVED, Colors::RED);
    }

    layout.Row(36, {{Messages::Settings::MSG_BLUE, Colors::BLUE,
                     [this]() {
                         ChangeTheme(Colors::BLUE);
                     }},
                    {Messages::Settings::MSG_GREEN, Colors::GREEN,
                     [this]() {
                         ChangeTheme(Colors::GREEN);
                     }},
                    {Messages::Settings::MSG_RED, Colors::RED, [this]() {
                         ChangeTheme(Colors::RED);
                     }}});

    layout.Space(12);
    layout.Button(
        Messages::Settings::MSG_CALIBRATE, 36, Colors::PANEL,
        [this]() {
            Calibrate();
        },
        2, UI::Icon::Target);
}

#pragma endregion Rendering
