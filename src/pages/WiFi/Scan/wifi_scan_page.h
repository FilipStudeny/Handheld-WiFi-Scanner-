#pragma once

#include "pages/WiFi/Shared/wifi_network_page.h"

// List of nearby WiFi networks
class WifiScanPage final : public WifiNetworkPage {
public:
#pragma region Initialization

    WifiScanPage(Navigation& navigation, DeviceState& deviceState)
        : WifiNetworkPage(navigation, deviceState, Page::Wifi, Messages::WiFi::MSG_NEARBY) {}

#pragma endregion Initialization

private:
    #pragma region Lifecycle
    void OnListEnter() override;
    void OnExit() override;
    void Update() override;
    #pragma endregion Lifecycle

    #pragma region Actions
    void ScanNetworks();
    bool scanRequested = false;
    #pragma endregion Actions

    #pragma region Rendering
    const std::vector<WifiEntry>& GetVisibleNetworks() const override;
    void RenderListToolbar(Layout& layout) override;
    const char* EmptyListMessage() const override;
    UI::ListItem MakeListItem(const WifiEntry& network) const override;
    bool HasMoreNetworks(int visibleNetworkCount) const override;
    #pragma endregion Rendering
};
