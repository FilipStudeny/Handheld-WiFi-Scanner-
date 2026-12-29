#include "pages/WiFi/Scan/wifi_scan_page.h"
#include "app/navigation/navigation.h"
#include "TouchUI/components/layout.h"
#include "app/ui/signal_style.h"

#pragma region Lifecycle

// Request a scan when the network list opens
void WifiScanPage::OnListEnter() {
    scanRequested = true;
    if (wifiService.GetRadioOperation() == RadioOperation::Idle) {
        scanRequested = false;
        wifiService.ScanNetworks();
    }
}

void WifiScanPage::OnExit() {
    WifiNetworkPage::OnExit();
    scanRequested = false;
    wifiService.CancelNetworkScan();
}

// Start the pending scan when the radio is free
void WifiScanPage::Update() {
    if (scanRequested && wifiService.GetRadioOperation() == RadioOperation::Idle) {
        scanRequested = false;
        wifiService.ScanNetworks();
    }
    WifiNetworkPage::Update();
}

#pragma endregion Lifecycle

#pragma region Actions

void WifiScanPage::ScanNetworks() {

    if (deviceState.GetWifiState().radio != RadioOperation::Idle) {
        return;
    }
    wifiService.ScanNetworks();
    RefreshList();
}

#pragma endregion Actions

#pragma region Rendering

const std::vector<WifiEntry>& WifiScanPage::GetVisibleNetworks() const {
    return wifiService.GetScannedNetworks();
}

void WifiScanPage::RenderListToolbar(Layout& layout) {
    const auto& state = deviceState.GetWifiState();
    const bool busy = state.radio != RadioOperation::Idle;

    layout.Row(24, {
        {Messages::WiFi::MSG_SAVED_TAB, Colors::PANEL, [this]() {
            navigation.Open(Page::WifiRemembered);
        }, 1, UI::Icon::Bookmark},
        {state.IsScanning() ? Messages::Common::MSG_SCANNING : Messages::Common::MSG_SCAN,
         Colors::PANEL, busy ? Layout::Action() : Layout::Action([this]() {
            ScanNetworks();
        }), 1, UI::Icon::Scan}
    });
}

const char* WifiScanPage::EmptyListMessage() const {
    const auto& state = deviceState.GetWifiState();
    if (state.IsScanning()) {
        return Messages::WiFi::MSG_SEARCHING_FOR_NETWORKS;
    }
    if (state.scan == ScanState::Failed) {
        return Messages::WiFi::MSG_SCAN_FAILED_TRY_AGAIN;
    }
    if (state.scan == ScanState::Idle) {
        return Messages::WiFi::MSG_PRESS_SCAN_NETWORKS;
    }
    return Messages::WiFi::MSG_NO_NETWORKS_FOUND;
}

// Show network security, channel and signal strength
UI::ListItem WifiScanPage::MakeListItem(const WifiEntry& network) const {

    const bool connected = deviceState.IsWifiConnected() &&
                           deviceState.GetWifiState().info.bssid == network.bssid;
    auto item = MakeNetworkTitle(network, connected);
    item.subtitle = String(WifiService::GetAuthenticationName(network.auth)) +
                    Messages::Common::SEPARATOR_CHANNEL_UPPER + String(network.channel);
    item.trailing = String(network.rssi) + Messages::Common::UNIT_DBM;
    item.trailingColor = UI::SignalColor(network.rssi);
    item.trailingIcon = UI::Icon::Right;
    if (wifiService.IsNetworkRemembered(network.ssid)) {
        item.subtitle += Messages::WiFi::MSG_SAVED_SUFFIX;
    }
    return item;
}

bool WifiScanPage::HasMoreNetworks(int visibleNetworkCount) const {

    return wifiService.GetDiscoveredNetworkCount() > visibleNetworkCount;
}

#pragma endregion Rendering
