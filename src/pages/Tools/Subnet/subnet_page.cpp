#include "app/ui/target_input/target_input_actions.h"
#include "utils/Networking/network_format.h"
#include "pages/Tools/Subnet/subnet_page.h"
#include <Arduino.h>
#include "constants.h"
#include "TouchUI/components/table.h"
#include "app/navigation/navigation.h"
#include "app/state/device_state.h"
#include <cstdio>
#include "utils/Networking/ipv4_subnet.h"

#pragma region Lifecycle

void SubnetPage::OnEnter() {
    targetInput.Reset();
    addressText = NetworkConfig::DEFAULT_SUBNET;
    wifiAvailable = deviceState.IsWifiConnected();
    UseConnectedNetworkSubnet();
}
void SubnetPage::OnExit() {
    targetInput.Reset();
    addressText = String();
    wifiAvailable = false;
}
void SubnetPage::Update() {
    if (wifiAvailable != deviceState.IsWifiConnected()) {
        wifiAvailable = deviceState.IsWifiConnected();
        navigation.Refresh();
    }
}

#pragma endregion Lifecycle

#pragma region Actions

// Fill the subnet input from the current connection
void SubnetPage::UseConnectedNetworkSubnet() {
    const auto* activeConnection = deviceState.GetActiveConnection();
    if (!activeConnection) {
        return;
    }
    const uint32_t subnetMask = NetworkFormat::ToIpv4Number(activeConnection->subnet);
    const int subnetPrefixLength = Ipv4Subnet::PrefixFromMask(subnetMask);
    if (subnetPrefixLength < 0) {
        return;
    }
    addressText = activeConnection->ip.toString() + "/" + String(subnetPrefixLength);
}

#pragma endregion Actions

#pragma region Rendering

void SubnetPage::Render(Layout& layout) {
    if (targetInput.IsOpen()) {
        targetInput.Render(layout, Messages::Subnet::MSG_ENTER_IPV4_CIDR);
        return;
    }
    layout.Button(
        addressText, 28, Colors::PANEL,
        [this]() {
            targetInput.Open();
            navigation.Refresh();
        },
        2, UI::Icon::Edit);
    layout.Button(
        Messages::Subnet::MSG_USE_CURRENT_WIFI, 25, wifiAvailable ? Colors::PANEL : Colors::BG,
        [this]() {
            if (wifiAvailable) {
                UseConnectedNetworkSubnet();
                navigation.Refresh();
            }
        },
        1, UI::Icon::Wifi);
    uint32_t ipv4Address;
    int subnetPrefixLength;
    if (!Ipv4Subnet::ParseCidr(addressText.c_str(), ipv4Address, subnetPrefixLength)) {
        layout.Label(Messages::Subnet::MSG_USE_IPV4_PREFIX_E_G_10_0_0_1_24, Colors::RED, 1, 18);
        return;
    }
    const auto subnetRange = Ipv4Subnet::Calculate(ipv4Address, subnetPrefixLength);
    char usableAddressCountText[24];
    snprintf(usableAddressCountText, sizeof(usableAddressCountText), Messages::Common::FORMAT_HOST_COUNT,
             static_cast<unsigned long long>(subnetRange.usableAddressCount));
    UI::Table::KeyValue(layout, Messages::Common::MSG_MASK, NetworkFormat::FormatIpv4(subnetRange.subnetMask), Colors::WHITE, 14);
    UI::Table::KeyValue(layout, Messages::Common::MSG_NETWORK, NetworkFormat::FormatIpv4(subnetRange.networkAddress), Colors::WHITE, 14);
    UI::Table::KeyValue(layout, Messages::Subnet::MSG_BROADCAST,
                        subnetPrefixLength >= 31 ? String(Messages::Subnet::MSG_NOT_APPLICABLE) : NetworkFormat::FormatIpv4(subnetRange.lastSubnetAddress),
                        Colors::WHITE, 14);
    UI::Table::KeyValue(layout, Messages::Subnet::MSG_FIRST_HOST, NetworkFormat::FormatIpv4(subnetRange.firstUsableAddress), Colors::GREEN, 14);
    UI::Table::KeyValue(layout, Messages::Subnet::MSG_LAST_HOST, NetworkFormat::FormatIpv4(subnetRange.lastUsableAddress), Colors::GREEN, 14);
    UI::Table::KeyValue(layout, Messages::Subnet::MSG_USABLE_HOSTS,
                        String(usableAddressCountText) + (subnetPrefixLength == 31 ? Messages::Subnet::MSG_P2P : ""), Colors::MUTED, 14);
}

#pragma endregion Rendering

#pragma region Input

bool SubnetPage::HandleTap(const Point& point) {
    return TargetInputActions::HandleTap(navigation, targetInput, point, addressText, Messages::Subnet::MSG_ENTER_IPV4_CIDR);
}
bool SubnetPage::HandleBack() {
    return TargetInputActions::Cancel(navigation, targetInput);
}

#pragma endregion Input
