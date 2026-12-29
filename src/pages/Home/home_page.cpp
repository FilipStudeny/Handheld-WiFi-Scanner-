#include "pages/Home/home_page.h"
#include "constants.h"
#include "app/navigation/navigation.h"
#include "TouchUI/components/card.h"
#include "TouchUI/components/layout.h"

#pragma region Rendering

// Build the main navigation menu
void HomePage::Render(Layout& layout) {
    UI::Card(layout, Messages::Common::MSG_WIFI, Messages::Home::MSG_WIFI_DESCRIPTION,
             UI::Icon::Wifi, Colors::MUTED, [this]() { navigation.Open(Page::Wifi); });
    UI::Card(layout, Messages::Common::MSG_TOOLS, Messages::Home::MSG_TOOLS_DESCRIPTION,
             UI::Icon::Tools, Colors::MUTED, [this]() { navigation.Open(Page::Tools); });
    UI::Card(layout, Messages::Common::MSG_DEVICE, Messages::Home::MSG_DEVICE_DESCRIPTION,
             UI::Icon::Device, Colors::MUTED, [this]() { navigation.Open(Page::Device); });
    UI::Card(layout, Messages::Common::MSG_SETTINGS, Messages::Home::MSG_SETTINGS_DESCRIPTION,
             UI::Icon::Settings, Colors::MUTED, [this]() { navigation.Open(Page::Settings); });
}

#pragma endregion Rendering
