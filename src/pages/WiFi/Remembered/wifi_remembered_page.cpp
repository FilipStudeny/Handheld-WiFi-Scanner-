#include "pages/WiFi/Remembered/wifi_remembered_page.h"
#include "app/navigation/navigation.h"
#include "TouchUI/components/layout.h"

#pragma region Rendering

const std::vector<WifiEntry>& WifiRememberedPage::GetVisibleNetworks() const {
    return wifiService.GetRememberedNetworks();
}

void WifiRememberedPage::RenderListToolbar(Layout& layout) {
    layout.Row(24, {
        {Messages::WiFi::MSG_NEARBY, Colors::PANEL, [this]() {
            navigation.Back();
        }, 1, UI::Icon::Wifi}
    });
}

const char* WifiRememberedPage::EmptyListMessage() const {
    return Messages::WiFi::MSG_NO_REMEMBERED_NETWORKS;
}

// Format a saved network for the list
UI::ListItem WifiRememberedPage::MakeListItem(const WifiEntry& network) const {
    const bool connected = deviceState.IsWifiConnected() &&
                           deviceState.GetWifiState().info.ssid == network.ssid;
    auto item = MakeNetworkTitle(network, connected);
    item.subtitle = String(WifiService::GetAuthenticationName(network.auth)) +
                    (connected ? Messages::WiFi::MSG_CONNECTED : Messages::WiFi::MSG_SAVED_SUFFIX);
    item.trailingIcon = UI::Icon::Right;
    return item;
}

#pragma endregion Rendering
