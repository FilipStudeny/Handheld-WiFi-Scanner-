#include "pages/WiFi/Shared/wifi_network_page.h"
#include "app/navigation/navigation.h"

#pragma region Lifecycle

void WifiNetworkPage::OnEnter() {

    networkList.Reset();
    OnListEnter();
}

void WifiNetworkPage::OnExit() {
    networkList.Reset();
}

// Refresh the list when network state changes
void WifiNetworkPage::Update() {
    if (displayedWifiSnapshotChangeCount != deviceState.GetWifiSnapshotChangeCount() ||
        displayedWifiStateChangeCount != wifiService.GetWifiStateChangeCount()) {
        navigation.Refresh();
    }
}

#pragma endregion Lifecycle

#pragma region Actions

void WifiNetworkPage::RefreshList() {
    networkList.Reset();
    navigation.Refresh();
}

void WifiNetworkPage::ScrollNetworkList(int rows) {
    if (networkList.Scroll(rows)) {
        navigation.Refresh();
    }
}

#pragma endregion Actions

#pragma region Input

// Open the network at the selected list position
bool WifiNetworkPage::HandleTap(const Point& point) {
    if (displayedScanResultsChangeCount != wifiService.GetScanResultsChangeCount() ||
        displayedRememberedNetworksChangeCount != wifiService.GetRememberedNetworksChangeCount()) {
        navigation.Refresh();
        return true;
    }

    const int index = networkList.FindItemAt(point);

    if (index < 0) {
        return false;
    }

    const auto& networks = GetVisibleNetworks();
    if (static_cast<size_t>(index) >= networks.size()) {
        return false;
    }

    navigation.OpenWifiNetwork(networks[index], Id());

    return true;
}

bool WifiNetworkPage::HandleSwipe(const Point& start, const Point& end) {
    if (!networkList.HandleSwipe(start, end)) {
        return false;
    }

    navigation.Refresh();

    return true;
}

#pragma endregion Input
