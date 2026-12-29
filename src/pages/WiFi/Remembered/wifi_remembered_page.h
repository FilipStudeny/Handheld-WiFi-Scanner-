#pragma once

#include "pages/WiFi/Shared/wifi_network_page.h"

// List of saved WiFi networks
class WifiRememberedPage final : public WifiNetworkPage {
public:
#pragma region Initialization

    WifiRememberedPage(Navigation& navigation, DeviceState& deviceState)
        : WifiNetworkPage(navigation, deviceState, Page::WifiRemembered,
                          Messages::WiFi::MSG_REMEMBERED_NETWORKS) {
    }

#pragma endregion Initialization

private:
    #pragma region Rendering
    const std::vector<WifiEntry>& GetVisibleNetworks() const override;
    void RenderListToolbar(Layout& layout) override;
    const char* EmptyListMessage() const override;
    UI::ListItem MakeListItem(const WifiEntry& network) const override;
    #pragma endregion Rendering
};
