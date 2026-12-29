#include "pages/WiFi/Shared/wifi_network_page.h"
#include "app/navigation/navigation.h"
#include "TouchUI/components/layout.h"
#include "TouchUI/renderer/ui.h"

#pragma region Rendering

void WifiNetworkPage::Render(Layout& layout) {
    displayedWifiSnapshotChangeCount = deviceState.GetWifiSnapshotChangeCount();
    displayedWifiStateChangeCount = wifiService.GetWifiStateChangeCount();
    RenderNetworkListView(layout);
}

// Build the shared scrollable network list
void WifiNetworkPage::RenderNetworkListView(Layout& layout) {
    RenderListToolbar(layout);

    const int visibleNetworkCount = static_cast<int>(GetVisibleNetworks().size());
    displayedScanResultsChangeCount = wifiService.GetScanResultsChangeCount();
    displayedRememberedNetworksChangeCount = wifiService.GetRememberedNetworksChangeCount();

    networkList.ScheduleItems(layout, 140, visibleNetworkCount, [this](int index) {
        return MakeListItem(GetVisibleNetworks()[index]);
    }, false, EmptyListMessage());

    String range = visibleNetworkCount ? String(networkList.FirstVisibleIndex() + 1) + Messages::Common::MSG_DASH +
                               String(min(visibleNetworkCount, networkList.FirstVisibleIndex() + networkList.VisibleCount())) + "/" +
                               String(visibleNetworkCount)
                         : String(Messages::WiFi::MSG_TEXT_0_NETWORKS);

    if (HasMoreNetworks(visibleNetworkCount)) {
        range += "+";
    }

    layout.Row(24, {{Messages::WiFi::MSG_UP, Colors::PANEL,
                     [this]() {
                         ScrollNetworkList(-1);
                     },
                     1, UI::Icon::Up},
                    {range, Colors::PANEL, nullptr, 1},
                    {Messages::WiFi::MSG_DOWN, Colors::PANEL,
                     [this]() {
                         ScrollNetworkList(1);
                     },
                     1, UI::Icon::Down}});
}

UI::ListItem WifiNetworkPage::MakeNetworkTitle(const WifiEntry& network, bool connected) const {
    UI::ListItem item;
    item.title = network.ssid.length() ? UI::FormatDisplayText(network.ssid, 35)
                                       : String(Messages::Common::MSG_HIDDEN);
    item.titleColor = connected ? Colors::GREEN : Colors::WHITE;
    return item;
}

#pragma endregion Rendering
