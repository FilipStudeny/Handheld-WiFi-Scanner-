#include "app/ui/target_input/target_input_actions.h"
#include "pages/Tools/Dns/dns_page.h"
#include "constants.h"
#include <Arduino.h>
#include "app/navigation/navigation.h"
#include "TouchUI/components/layout.h"
#include "TouchUI/components/table.h"

#pragma region Lifecycle

void DnsPage::ResetPageState() {
    resolver.ClearDnsQuery();
    targetInput.Reset();
    targetHostname = NetworkConfig::DEFAULT_DNS_HOST;
    lookupStartedAtMs = lookupDurationMs = 0;
    wasWifiConnected = false;
}
void DnsPage::OnEnter() {
    ResetPageState();
    isPageActive = true;
    wasWifiConnected = deviceState.IsWifiConnected();
}
void DnsPage::OnExit() {
    isPageActive = false;
    ResetPageState();
}
// Update the page when the DNS result changes
void DnsPage::Update() {
    if (!isPageActive) {
        return;
    }
    const bool connected = deviceState.IsWifiConnected();
    const bool changed = resolver.CheckDnsResponse();
    if (changed && resolver.GetStatus() != DnsResolver::Status::Resolving) {
        lookupDurationMs = millis() - lookupStartedAtMs;
    }
    if (!connected && connected != wasWifiConnected) {
        targetInput.Cancel();
    }
    if (changed || connected != wasWifiConnected) {
        navigation.Refresh();
    }
    wasWifiConnected = connected;
}

#pragma endregion Lifecycle

#pragma region Rendering

void DnsPage::Render(Layout& layout) {
    if (targetInput.IsOpen()) {
        targetInput.Render(layout, Messages::Dns::MSG_ENTER_HOSTNAME);
        return;
    }
    const bool connected = deviceState.IsWifiConnected();
    const auto status = resolver.GetStatus();
    const bool busy = status == DnsResolver::Status::Resolving;
    layout.Button(
        targetHostname, 26, Colors::PANEL,
        [this]() {
            if (resolver.GetStatus() == DnsResolver::Status::Resolving || !deviceState.IsWifiConnected()) {
                return;
            }
            targetInput.Open();
            navigation.Refresh();
        },
        2, UI::Icon::Edit);
    layout.Row(24, {{Messages::Dns::MSG_RESOLVE, connected && !busy ? Colors::GREEN : Colors::PANEL,
                     [this]() {
                         if (!deviceState.IsWifiConnected() ||
                             resolver.GetStatus() == DnsResolver::Status::Resolving) {
                             return;
                         }
                         lookupStartedAtMs = millis();
                         lookupDurationMs = 0;
                         resolver.ResolveHostname(targetHostname);
                         navigation.Refresh();
                     },
                     2, UI::Icon::Globe},
                    {Messages::Common::MSG_CANCEL_CLEAR, Colors::PANEL,
                     [this]() {
                         resolver.ClearDnsQuery();
                         lookupDurationMs = 0;
                         navigation.Refresh();
                     },
                     2, UI::Icon::Clear}});
    layout.Label(!connected                            ? String(Messages::Common::MSG_WIFI_DISCONNECTED)
                 : status == DnsResolver::Status::Idle ? String(Messages::Dns::MSG_READY_IPV4_A_RECORD)
                                                       : resolver.GetMessage(),
                 !connected || status == DnsResolver::Status::Error ? Colors::RED : Colors::WHITE, 1, 12);
    const auto* activeConnection = deviceState.GetActiveConnection();
    String server = status == DnsResolver::Status::Idle && activeConnection ? activeConnection->dns.toString()
                                                                            : resolver.GetDnsServer().toString();
    const bool resolved = status == DnsResolver::Status::Resolved;
    UI::Table::KeyValue(layout, Messages::Device::MSG_PRIMARY_DNS, server, Colors::WHITE, 16);
    UI::Table::KeyValue(layout, Messages::Device::MSG_IPV4_ADDRESS,
                        resolved ? resolver.GetResolvedAddress().toString() : String(Messages::Common::MSG_NO_VALUE),
                        resolved ? Colors::GREEN : Colors::MUTED, 16);
    UI::Table::KeyValue(layout, Messages::Dns::MSG_TIME,
                        resolved ? String(lookupDurationMs) + Messages::Common::UNIT_MS
                                 : String(Messages::Common::MSG_NO_VALUE), Colors::WHITE, 16);
}

#pragma endregion Rendering

#pragma region Input

bool DnsPage::HandleTap(const Point& point) {
    return TargetInputActions::HandleTap(navigation, targetInput, point, targetHostname, Messages::Dns::MSG_ENTER_HOSTNAME, [this]() {
        resolver.ClearDnsQuery();
        lookupDurationMs = 0;
    });
}
bool DnsPage::HandleBack() {
    return TargetInputActions::Cancel(navigation, targetInput);
}

#pragma endregion Input
