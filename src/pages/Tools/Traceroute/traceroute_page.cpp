#include "app/ui/target_input/target_input_actions.h"
#include "pages/Tools/Traceroute/traceroute_page.h"
#include "constants.h"
#include <Arduino.h>
#include "app/navigation/navigation.h"
#include "TouchUI/components/layout.h"

#pragma region Lifecycle

void TraceroutePage::ResetPageState() {
    tracerouteService.ClearTracerouteResults();
    targetInput.Reset();
    hopList.Reset();
    targetHost = NetworkConfig::DEFAULT_PING_HOST;
    followLatestHop = true;
    wasWifiConnected = false;
}
void TraceroutePage::OnEnter() {
    ResetPageState();
    isPageActive = true;
    wasWifiConnected = deviceState.IsWifiConnected();
}
// Stop the test when leaving the page
void TraceroutePage::OnExit() {
    isPageActive = false;
    ResetPageState();
}
// Check for new traceroute results
void TraceroutePage::Update() {
    if (!isPageActive) {
        return;
    }
    const bool connected = deviceState.IsWifiConnected();
    const bool changed = tracerouteService.ProcessTracerouteReplies();
    if (connected != wasWifiConnected && !connected) {
        targetInput.Cancel();
    }
    if (changed || connected != wasWifiConnected) {
        navigation.Refresh();
    }
    wasWifiConnected = connected;
}

#pragma endregion Lifecycle

#pragma region Rendering

void TraceroutePage::Render(Layout& layout) {
    if (targetInput.IsOpen()) {
        targetInput.Render(layout, Messages::Common::MSG_ENTER_IPV4_OR_HOSTNAME);
        return;
    }
    const bool connected = deviceState.IsWifiConnected();
    const bool busy = tracerouteService.IsBusy();
    layout.Row(24, {{targetHost, Colors::PANEL,
                     [this]() {
                         if (tracerouteService.IsBusy() || !deviceState.IsWifiConnected()) {
                             return;
                         }
                         targetInput.Open();
                         navigation.Refresh();
                     },
                     2, UI::Icon::Edit},
                    {Messages::Common::MSG_GATEWAY, Colors::PANEL,
                     [this]() {
                         const auto* c = deviceState.GetActiveConnection();
                         if (!c || tracerouteService.IsBusy()) {
                             return;
                         }
                         targetHost = c->gateway.toString();
                         tracerouteService.ClearTracerouteResults();
                         hopList.Reset();
                         followLatestHop = true;
                         navigation.Refresh();
                     },
                     2, UI::Icon::Gateway}});
    layout.Row(22, {{Messages::Common::MSG_START, connected && !busy ? Colors::GREEN : Colors::PANEL,
                     [this]() {
                         if (tracerouteService.IsBusy() || !deviceState.IsWifiConnected()) {
                             return;
                         }
                         hopList.Reset();
                         followLatestHop = true;
                         tracerouteService.TraceRouteToAddress(targetHost);
                         navigation.Refresh();
                     },
                     2, UI::Icon::Play},
                    {Messages::Common::MSG_STOP, busy ? Colors::RED : Colors::PANEL,
                     [this]() {
                         tracerouteService.StopTraceroute();
                         navigation.Refresh();
                     },
                     2, UI::Icon::Stop}});
    layout.Label(connected
                     ? tracerouteService.GetMessage() +
                           (tracerouteService.GetAddress().length()
                                ? String(Messages::Common::SEPARATOR_PIPE) + tracerouteService.GetAddress()
                                : String())
                     : String(Messages::Common::MSG_WIFI_DISCONNECTED),
                 connected ? Colors::WHITE : Colors::RED, 1, 12);
    hopList.Header(layout, 12, {{Messages::Traceroute::MSG_HOP_PROBE_COLUMN, Colors::MUTED},
                                {Messages::Traceroute::MSG_ROUTER_IP_COLUMN, Colors::MUTED},
                                {Messages::Traceroute::MSG_RTT_COLUMN, Colors::MUTED}});
    hopList.ScheduleRows(layout, 112, tracerouteService.GetHopCount(), [this](int hopResultIndex) {
        const auto& hopResult = tracerouteService.GetHop(hopResultIndex);
        const bool timeout = hopResult.replyType == TracerouteReply::Timeout;
        String timing;
        if (!timeout) {
            timing = String(hopResult.roundTripTimeMs) + Messages::Common::UNIT_MS;
            if (hopResult.replyType == TracerouteReply::EchoReply) {
                timing += Messages::Traceroute::MSG_OK;
            } else if (hopResult.replyType == TracerouteReply::DestinationUnreachable) {
                timing += Messages::Common::MSG_WARNING_MARK;
            }
        }
        const uint16_t color = hopResult.replyType == TracerouteReply::EchoReply ? Colors::GREEN :
                               hopResult.replyType == TracerouteReply::DestinationUnreachable ? Colors::RED : Colors::WHITE;
        return UI::Table::Cells{{String(hopResult.hopNumber) + "." + String(hopResult.probeNumber), Colors::MUTED},
                                {timeout ? String(Messages::Traceroute::MSG_TIMEOUT) : hopResult.routerAddress.toString(),
                                 timeout ? Colors::RED : Colors::WHITE}, {timing, color}};
    }, followLatestHop);
}

#pragma endregion Rendering

#pragma region Input

bool TraceroutePage::HandleSwipe(const Point& start, const Point& end) {
    if (!isPageActive || targetInput.IsOpen() || !hopList.HandleSwipe(start, end)) {
        return false;
    }
    followLatestHop = hopList.IsAtEnd();
    navigation.Refresh();
    return true;
}
bool TraceroutePage::HandleTap(const Point& point) {
    return TargetInputActions::HandleTap(navigation, targetInput, point, targetHost, Messages::Common::MSG_ENTER_IP_OR_HOSTNAME, [this]() {
        tracerouteService.ClearTracerouteResults();
        hopList.Reset();
        followLatestHop = true;
    });
}
bool TraceroutePage::HandleBack() {
    return TargetInputActions::Cancel(navigation, targetInput);
}

#pragma endregion Input
