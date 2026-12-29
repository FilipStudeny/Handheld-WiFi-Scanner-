#include "pages/Tools/Health/health_page.h"
#include "constants.h"
#include "TouchUI/components/table.h"
#include <Arduino.h>
#include "app/navigation/navigation.h"
#include "app/state/device_state.h"

#pragma region Lifecycle

void HealthPage::ClearHealthCheckResults() {
    pingService.CancelPingAndClearResults();
    tcpConnectService.ClearTcpTest();
    dnsResolver.ClearDnsQuery();
    currentTestStage = Stage::Idle;
    localAddressResult = {};
    gatewayPingResult = {};
    internetConnectionResult = {};
    dnsTestResult = {};
}
void HealthPage::OnEnter() {
    ClearHealthCheckResults();
}
void HealthPage::OnExit() {
    ClearHealthCheckResults();
}

#pragma endregion Lifecycle

#pragma region Actions

// Check the local address and start the gateway test
void HealthPage::RunNetworkHealthCheck() {
    if (IsBusy() || !navigation.CanOpen(Page::Health)) {
        return;
    }
    ClearHealthCheckResults();
    const auto* connection = deviceState.GetActiveConnection();
    if (!connection) {
        return;
    }
    const IPAddress zero(0, 0, 0, 0);
    const IPAddress local = connection->ip;
    const IPAddress router = connection->gateway;
    localAddressResult = {local == zero ? String(Messages::Health::MSG_MISSING_IPV4) : local.toString(),
          local == zero ? Colors::RED : Colors::GREEN};
    if (router == zero) {
        gatewayPingResult = {Messages::Health::MSG_NO_GATEWAY_CONFIGURED, Colors::RED};
        TestInternetConnection();
    } else {
        currentTestStage = Stage::Gateway;
        gatewayPingResult = {Messages::Health::MSG_PINGING_GATEWAY, Colors::WHITE};
        pingService.SendPingToAddress(router.toString(), NetworkConfig::HEALTH_PING_COUNT);
    }
    navigation.Refresh();
}
void HealthPage::TestInternetConnection() {
    currentTestStage = Stage::Internet;
    internetConnectionResult = {Messages::Common::MSG_CONNECTING, Colors::WHITE};
    tcpConnectService.TestTcpConnection(NetworkConfig::HEALTH_TCP_HOST, NetworkConfig::HEALTH_TCP_PORT);
}
void HealthPage::TestDnsResolution() {
    currentTestStage = Stage::Dns;
    dnsTestResult = {Messages::Common::MSG_RESOLVING, Colors::WHITE};
    dnsResolver.ResolveHostname(NetworkConfig::DEFAULT_DNS_HOST);
}

#pragma endregion Actions

#pragma region Update

// Run the gateway, internet and DNS tests in sequence
void HealthPage::Update() {
    if (currentTestStage == Stage::Gateway) {
        pingService.ProcessPingReplies();
        if (pingService.IsBusy()) {
            return;
        }
        const auto& pingResults = pingService.GetResults();
        if (pingResults.receivedReplyCount) {
            gatewayPingResult = {String(pingResults.receivedReplyCount) + "/" + String(NetworkConfig::HEALTH_PING_COUNT) +
                           Messages::Health::MSG_AVG_SUFFIX + String(pingResults.AverageMs()) +
                           Messages::Common::UNIT_MS,
                       pingResults.receivedReplyCount == NetworkConfig::HEALTH_PING_COUNT ? Colors::GREEN : Colors::MUTED};
        } else {
            gatewayPingResult = {pingService.GetStatus() == PingStatus::Error ? pingService.GetMessage()
                                                             : String(Messages::Health::MSG_NO_ICMP_REPLY),
                       Colors::MUTED};
        }
        pingService.CancelPingAndClearResults();
        TestInternetConnection();
        navigation.Refresh();
    } else if (currentTestStage == Stage::Internet) {
        tcpConnectService.CheckTcpConnection();
        if (tcpConnectService.IsBusy()) {
            return;
        }
        if (tcpConnectService.GetStatus() == TcpConnectService::Status::Connected) {
            internetConnectionResult = {Messages::Health::MSG_REACHABLE + String(tcpConnectService.GetDurationMs()) +
                            Messages::Common::UNIT_MS,
                        Colors::GREEN};
        } else {
            internetConnectionResult = {tcpConnectService.GetMessage(), Colors::MUTED};
        }
        tcpConnectService.ClearTcpTest();
        TestDnsResolution();
        navigation.Refresh();
    } else if (currentTestStage == Stage::Dns) {
        dnsResolver.CheckDnsResponse();
        if (dnsResolver.GetStatus() == DnsResolver::Status::Resolving) {
            return;
        }
        if (dnsResolver.GetStatus() == DnsResolver::Status::Resolved) {
            dnsTestResult = {dnsResolver.GetResolvedAddress().toString(), Colors::GREEN};
        } else {
            dnsTestResult = {dnsResolver.GetMessage(), Colors::RED};
        }
        dnsResolver.ClearDnsQuery();
        currentTestStage = Stage::Done;
        navigation.Refresh();
    }
}

#pragma endregion Update

#pragma region Rendering

void HealthPage::Render(Layout& layout) {
    layout.Row(27)
        .Add(
            Messages::Health::MSG_RUN_CHECK, IsBusy() ? Colors::PANEL : Colors::GREEN,
            [this]() {
                RunNetworkHealthCheck();
            },
            2, UI::Icon::Play)
        .Add(
            Messages::Common::MSG_CANCEL_CLEAR, Colors::PANEL,
            [this]() {
                ClearHealthCheckResults();
                navigation.Refresh();
            },
            1, UI::Icon::Clear)
        .Build();
    const auto row = [&layout](const char* label, const Result& result) {
        UI::Table::Row(layout, 17, {{45}, {55}},
                       {{label, Colors::MUTED}, {result.text, result.color ? result.color : Colors::MUTED}});
    };
    row(Messages::Health::MSG_LOCAL_IPV4, localAddressResult);
    row(Messages::Health::MSG_GATEWAY_ICMP, gatewayPingResult);
    row((String(NetworkConfig::HEALTH_TCP_HOST) + ":" + String(NetworkConfig::HEALTH_TCP_PORT)).c_str(),
        internetConnectionResult);
    row((String(Messages::Health::MSG_DNS_TARGET) + NetworkConfig::DEFAULT_DNS_HOST).c_str(), dnsTestResult);
    layout.Label(currentTestStage == Stage::Done ? Messages::Health::MSG_CHECKS_FINISHED_REVIEW_EACH_RESULT
                 : IsBusy()           ? Messages::Health::MSG_CHECKING_NETWORK
                                      : Messages::Health::MSG_TESTS_LOCAL_AND_PUBLIC_CONNECTIVITY,
                 Colors::WHITE, 1, 14);
    layout.Label(Messages::Health::MSG_ICMP_MAY_BE_BLOCKED_TCP_IS_NOT_HTTPS, Colors::MUTED, 1, 14);
}

#pragma endregion Rendering
