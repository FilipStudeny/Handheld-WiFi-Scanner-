#include "utils/Networking/network_format.h"
#include "pages/Tools/Lan/lan_page.h"
#include "hardware/Devices/Devices.h"
#include "constants.h"
#include "app/navigation/navigation.h"
#include "app/state/device_state.h"
#include "TouchUI/components/layout.h"
#include "TouchUI/components/table.h"
#include "TouchUI/components/progress_bar.h"

#pragma region Helpers

namespace {
    String Evidence(const LanDiscoveryService::Host& discoveredHost) {
        if (discoveredHost.isLocalDevice) {
            return Messages::Lan::MSG_THIS_ESP32;
        }
        if (discoveredHost.receivedEchoReply) {
            return Messages::Lan::MSG_ICMP_REPLY + String(discoveredHost.roundTripTimeMs) + Messages::Common::UNIT_MS;
        }
        return Messages::Lan::MSG_ARP_CACHE_ONLY_UNCONFIRMED;
    }
}

#pragma endregion Helpers

#pragma region Lifecycle

void LanPage::ClearNetworkScanResults() {
    lanDiscoveryService.ClearDiscoveredHosts();
    discoveredHostList.Reset();
    selectedHostIndex = -1;
    isResultsRefreshPending = false;
    lastResultsRefreshAtMs = 0;
}
void LanPage::OnEnter() {
    ClearNetworkScanResults();
}
void LanPage::OnExit() {
    ClearNetworkScanResults();
}

#pragma endregion Lifecycle

#pragma region Actions

// Start discovering hosts on the local network
void LanPage::StartLocalNetworkScan() {
    if (lanDiscoveryService.IsBusy()) {
        return;
    }
    ClearNetworkScanResults();
    ++discoveryResultsChangeCount;
    lanDiscoveryService.ScanLocalNetwork();
    navigation.Refresh();
}

#pragma endregion Actions

#pragma region Update

// Poll discovery progress and refresh the results
void LanPage::Update() {
    if (lanDiscoveryService.CheckDiscoveryProgress()) {
        isResultsRefreshPending = true;
    }
    if (isResultsRefreshPending && (!lanDiscoveryService.IsBusy() || millis() - lastResultsRefreshAtMs >= 150)) {
        isResultsRefreshPending = false;
        lastResultsRefreshAtMs = millis();
        navigation.Refresh();
    }
}

#pragma endregion Update

#pragma region Rendering

void LanPage::Render(Layout& layout) {
    if (selectedHostIndex >= 0 && selectedHostIndex < lanDiscoveryService.GetDiscoveredHostCount()) {
        RenderDetails(layout);
        return;
    }
    const bool isDiscoveryRunning = lanDiscoveryService.IsBusy();
    const auto* connection = deviceState.GetActiveConnection();
    if (lanDiscoveryService.GetStatus() == LanDiscoveryService::Status::Ready) {
        UI::ProgressBar(layout,
                        connection ? Messages::Lan::MSG_LOCAL_IP + connection->ip.toString()
                                   : String(Messages::Common::MSG_WIFI_DISCONNECTED),
                        Messages::Lan::MSG_LOCAL_SUBNET_ONLY_24_32, 0, Colors::Accent());
    } else {
        const auto& scanPlan = lanDiscoveryService.GetScanPlan();
        const String range = scanPlan.localIpv4Address ? NetworkFormat::FormatIpv4(scanPlan.firstHostAddress) +
                                             Messages::Common::SEPARATOR_RANGE +
                                             NetworkFormat::FormatIpv4(scanPlan.lastHostAddress)
                                       : String(Messages::Lan::MSG_NO_VALID_SCAN_RANGE);
        const String summary = Messages::Lan::MSG_CHECKED + String(lanDiscoveryService.GetCheckedRemoteAddressCount()) + "/" +
                               String(scanPlan.remoteHostAddressCount) + Messages::Lan::MSG_FOUND +
                               String(lanDiscoveryService.GetDiscoveredHostCount()) + Messages::Lan::MSG_INCL_SELF;
        const int scanProgressPercent = scanPlan.remoteHostAddressCount ? static_cast<int>(
            static_cast<uint64_t>(lanDiscoveryService.GetCheckedRemoteAddressCount()) * 100u / scanPlan.remoteHostAddressCount) : 0;
        UI::ProgressBar(layout, range, summary, scanProgressPercent, Colors::Accent());
    }
    layout.Row(27)
        .Add(
            Messages::Common::MSG_START, isDiscoveryRunning ? Colors::PANEL : Colors::GREEN,
            [this]() {
                StartLocalNetworkScan();
            },
            2, UI::Icon::Play)
        .Add(
            Messages::Common::MSG_STOP, isDiscoveryRunning ? Colors::RED : Colors::PANEL,
            [this]() {
                lanDiscoveryService.StopNetworkDiscovery();
                navigation.Refresh();
            },
            2, UI::Icon::Stop)
        .Build();
    layout.Label(lanDiscoveryService.GetStatusMessage(),
                 lanDiscoveryService.GetStatus() == LanDiscoveryService::Status::Error ? Colors::RED : Colors::MUTED, 1,
                 13);
    discoveredHostList.ScheduleItems(layout, 100, lanDiscoveryService.GetDiscoveredHostCount(), [this](int hostIndex) {
        const auto& discoveredHost = lanDiscoveryService.GetDiscoveredHost(hostIndex);
        UI::ListItem item;
        item.title = NetworkFormat::FormatIpv4(discoveredHost.ipv4Address);
        if (discoveredHost.isGateway) {
            item.title += Messages::Lan::MSG_GATEWAY;
        } else if (discoveredHost.isLocalDevice) {
            item.title += Messages::Lan::MSG_SELF;
        }
        item.subtitle = Evidence(discoveredHost);
        item.subtitleColor = discoveredHost.isLocalDevice || discoveredHost.receivedEchoReply ? Colors::GREEN : Colors::MUTED;
        item.trailingIcon = UI::Icon::Right;
        item.trailingColor = Colors::MUTED;
        return item;
    });
}
void LanPage::RenderDetails(Layout& layout) {
    const auto& discoveredHost = lanDiscoveryService.GetDiscoveredHost(selectedHostIndex);
    layout.Label(NetworkFormat::FormatIpv4(discoveredHost.ipv4Address), Colors::WHITE, 2, 22);
    layout.Label(discoveredHost.isLocalDevice     ? Messages::Lan::MSG_DEVICE_THIS_ESP32
                 : discoveredHost.isGateway ? Messages::Lan::MSG_DEVICE_CONFIGURED_GATEWAY
                                : Messages::Lan::MSG_DEVICE_UNKNOWN_TYPE,
                 Colors::MUTED, 1, 16);
    UI::Table::KeyValue(layout, Messages::Lan::MSG_MAC, LanDiscoveryService::FormatMac(discoveredHost));
    layout.Label(Evidence(discoveredHost), discoveredHost.isLocalDevice || discoveredHost.receivedEchoReply ? Colors::GREEN : Colors::MUTED, 1, 16);
    if (!discoveredHost.isLocalDevice && !discoveredHost.receivedEchoReply) {
        layout.Label(Messages::Lan::MSG_CACHE_MAY_BE_STALE_ONLINE_NOT_PROVEN, Colors::MUTED, 1, 16);
    }
    if (!discoveredHost.isLocalDevice && discoveredHost.hasMacAddress) {
        layout.Label(Messages::Lan::MSG_MAC_FROM_LOCAL_ARP_CACHE, Colors::MUTED, 1, 16);
    }
    layout.Label(Messages::Lan::MSG_HOSTNAMES_ARE_NOT_QUERIED, Colors::MUTED, 1, 16);
    layout.Button(
        Messages::Lan::MSG_BACK_TO_RESULTS, 30, Colors::PANEL,
        [this]() {
            selectedHostIndex = -1;
            navigation.Refresh();
        },
        2, UI::Icon::Back);
}

#pragma endregion Rendering

#pragma region Input

bool LanPage::HandleTap(const Point& point) {
    if (selectedHostIndex >= 0) {
        return false;
    }
    const int hostIndex = discoveredHostList.FindItemAt(point);
    if (hostIndex < 0 || hostIndex >= lanDiscoveryService.GetDiscoveredHostCount()) {
        return false;
    }
    selectedHostIndex = hostIndex;
    navigation.Refresh();
    return true;
}
bool LanPage::HandleSwipe(const Point& start, const Point& end) {
    if (selectedHostIndex >= 0 || !discoveredHostList.HandleSwipe(start, end)) {
        return false;
    }
    navigation.Refresh();
    return true;
}
bool LanPage::HandleBack() {
    if (selectedHostIndex < 0) {
        return false;
    }
    selectedHostIndex = -1;
    navigation.Refresh();
    return true;
}

#pragma endregion Input
