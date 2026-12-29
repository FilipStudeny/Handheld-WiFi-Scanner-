#include "app/ui/target_input/target_input_actions.h"
#include "pages/Tools/Ping/ping_page.h"
#include "constants.h"
#include <Arduino.h>

#include "app/navigation/navigation.h"
#include "TouchUI/components/layout.h"

#pragma region Rendering

void PingPage::Render(Layout& layout) {
    const auto* connection = deviceState.GetActiveConnection();
    const bool busy = pingService.IsBusy();
    if (targetInput.IsOpen()) {
        targetInput.Render(layout, Messages::Common::MSG_ENTER_IPV4_OR_HOSTNAME);
        return;
    }
    if (!connection && !busy && pingService.GetStatus() == PingStatus::Ready) {
        layout.Label(Messages::Ping::MSG_NOT_CONNECTED_TO_WIFI, Colors::RED, 1, 20);
        layout.Label(Messages::Ping::MSG_CONNECT_TO_A_NETWORK_FIRST, Colors::MUTED, 1, 16);
        layout.Button(
            Messages::Common::MSG_WIFI, 36, Colors::PANEL,
            [this]() {
                navigation.Open(Page::Wifi);
            },
            2, UI::Icon::Wifi);
        return;
    }

    layout.Row(24, {{targetHost, Colors::PANEL,
                     [this]() {
                         OpenTargetInput();
                     },
                     2, UI::Icon::Edit},
                    {Messages::Common::MSG_GATEWAY, Colors::PANEL,
                     [this]() {
                         if (pingService.IsBusy()) {
                             return;
                         }
                         const auto* activeConnection = deviceState.GetActiveConnection();
                         if (!activeConnection) {
                             return;
                         }
                         targetHost = activeConnection->gateway.toString();
                         ClearPingResults();
                         navigation.Refresh();
                     },
                     2, UI::Icon::Gateway},
                    {Messages::Ping::MSG_COUNT + String(packetCount), Colors::PANEL,
                     [this]() {
                         if (pingService.IsBusy()) {
                             return;
                         }
                         packetCount = packetCount == NetworkConfig::DEFAULT_PING_COUNT
                                           ? NetworkConfig::MEDIUM_PING_COUNT
                                       : packetCount == NetworkConfig::MEDIUM_PING_COUNT
                                           ? NetworkConfig::MAX_PING_COUNT
                                           : NetworkConfig::DEFAULT_PING_COUNT;
                         ClearPingResults();
                         navigation.Refresh();
                     },
                     2, UI::Icon::PacketCount}});
    layout.Row(22, {{Messages::Common::MSG_START, busy ? Colors::PANEL : Colors::GREEN,
                     [this]() {
                         StartPing();
                     },
                     2, UI::Icon::Play},
                    {Messages::Common::MSG_STOP, busy ? Colors::RED : Colors::PANEL,
                     [this]() {
                         pingService.StopPinging();
                         navigation.Refresh();
                     },
                     2, UI::Icon::Stop}});

    const auto& pingResults = pingService.GetResults();
    layout.Label(!connection ? String(Messages::Common::MSG_WIFI_DISCONNECTED)
                             : pingService.GetMessage() +
                                   (pingService.GetAddress().length()
                                        ? String(Messages::Common::SEPARATOR_PIPE) + pingService.GetAddress()
                                        : String()),
                 !connection || pingService.GetStatus() == PingStatus::Error ? Colors::RED : Colors::WHITE, 1,
                 12);
    layout.Label(Messages::Ping::MSG_SENT + String(pingResults.sentPacketCount) + Messages::Ping::MSG_RECV +
                     String(pingResults.receivedReplyCount) + Messages::Ping::MSG_LOSS +
                     (pingResults.sentPacketCount ? String(pingResults.LossPercent()) + Messages::Common::UNIT_PERCENT
                                  : String(Messages::Common::MSG_NO_VALUE)),
                 Colors::WHITE, 1, 12);
    layout.Label(pingResults.receivedReplyCount
                     ? Messages::Ping::MSG_MIN_AVG_MAX + String(pingResults.minimumRoundTripTimeMs) + "/" +
                           String(pingResults.AverageMs()) + "/" + String(pingResults.maximumRoundTripTimeMs) + Messages::Common::UNIT_MS
                     : String(Messages::Ping::MSG_NO_TIMING_STATS),
                 Colors::GREEN, 1, 12);
    replyList.ScheduleItems(layout, 98, pingService.GetReplyCount(), [this](int replyIndex) {
        const auto& reply = pingService.GetReply(replyIndex);
        const bool timedOut = reply.kind == PingReplyKind::Timeout;
        UI::ListItem item;
        item.title = timedOut ? Messages::Ping::MSG_REQUEST + String(reply.sequence) +
                                    Messages::Ping::MSG_TIMEOUT_SUFFIX
                              : Messages::Ping::MSG_REPLY + String(reply.sequence) +
                                    Messages::Common::SEPARATOR_LABEL + String(reply.elapsedMs) +
                                    Messages::Common::UNIT_MS;
        item.titleColor = timedOut ? Colors::RED : Colors::WHITE;
        return item;
    }, followLatestReply);
}

#pragma endregion Rendering

#pragma region Lifecycle

void PingPage::ResetPageState() {
    pingService.CancelPingAndClearResults();
    replyList.Reset();
    followLatestReply = true;
    targetInput.Reset();
    targetHost = NetworkConfig::DEFAULT_PING_HOST;

    packetCount = NetworkConfig::DEFAULT_PING_COUNT;
    wasWifiConnected = false;
}

void PingPage::OnEnter() {
    ResetPageState();
    isPageActive = true;
    wasWifiConnected = deviceState.IsWifiConnected();
}

void PingPage::OnExit() {
    isPageActive = false;
    ResetPageState();
}

// Check for new ping replies
void PingPage::Update() {
    if (!isPageActive) {
        return;
    }
    const bool connected = deviceState.IsWifiConnected();
    const bool changed = pingService.ProcessPingReplies();
    if (navigation.Current() == Page::Ping && (changed || connected != wasWifiConnected)) {
        if (!connected) {
            targetInput.Cancel();
        }
        navigation.Refresh();
    }
    wasWifiConnected = connected;
}

#pragma endregion Lifecycle

#pragma region Actions

void PingPage::OpenTargetInput() {
    if (!isPageActive || pingService.IsBusy() || !deviceState.IsWifiConnected()) {
        return;
    }
    targetInput.Open();
    navigation.Refresh();
}

// Start the ping test for the entered target
void PingPage::StartPing() {
    if (!isPageActive || pingService.IsBusy()) {
        return;
    }
    if (!deviceState.IsWifiConnected()) {
        return;
    }
    replyList.Reset();
    followLatestReply = true;
    pingService.SendPingToAddress(targetHost, packetCount);
    navigation.Refresh();
}

void PingPage::ClearPingResults() {
    pingService.ClearPingResults();
    replyList.Reset();
    followLatestReply = true;
}

#pragma endregion Actions

#pragma region Input

bool PingPage::HandleTap(const Point& point) {
    return TargetInputActions::HandleTap(navigation, targetInput, point, targetHost, Messages::Common::MSG_ENTER_IP_OR_HOSTNAME, [this]() {
        ClearPingResults();
    });
}

bool PingPage::HandleBack() {
    return TargetInputActions::Cancel(navigation, targetInput);
}

bool PingPage::HandleSwipe(const Point& start, const Point& end) {
    if (!isPageActive || targetInput.IsOpen() || !replyList.HandleSwipe(start, end)) {
        return false;
    }
    followLatestReply = replyList.IsAtEnd();
    navigation.Refresh();
    return true;
}

#pragma endregion Input
