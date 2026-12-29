#include "pages/Tools/Activity/activity_page.h"
#include "hardware/Devices/Devices.h"
#include "constants.h"
#include "app/navigation/navigation.h"
#include "app/state/device_state.h"
#include "TouchUI/components/layout.h"
#include "TouchUI/graphs/line_graph.h"
#include <algorithm>

#pragma region Lifecycle

ActivityPage::ActivityPage(Navigation& nav, DeviceState& deviceState)
    : PageBase(nav, Page::Activity, Messages::Activity::MSG_WIFI_ACTIVITY), deviceState(deviceState) {
}
void ActivityPage::OnEnter() {
    frameRateHistory.Clear();
    monitoredChannel = 0;
    monitorStatusMessage = Messages::Activity::MSG_TAP_START_TO_MONITOR;
    ++activityHistoryChangeCount;
}
// Stop monitoring when the page is closed
void ActivityPage::OnExit() {
    wifiActivityService.StopMonitoringAndClearSamples();
    frameRateHistory.Clear();
    monitoredChannel = 0;
    monitorStatusMessage = String();
    activityHistoryChangeCount = 0;
}

#pragma endregion Lifecycle

#pragma region Actions

void ActivityPage::StartActivityMonitoring() {
    auto& wifiService = deviceState.GetWiFiService();
    if (!wifiService.IsConnected() || wifiService.GetRadioOperation() != RadioOperation::Idle) {
        monitorStatusMessage = Messages::Activity::MSG_CONNECT_WIFI_WAIT_FOR_RADIO;
        return;
    }
    const int connectedChannel = WiFi.channel();
    if (connectedChannel <= 0 || connectedChannel > 255) {
        monitorStatusMessage = Messages::Activity::MSG_NO_VALID_CHANNEL;
        return;
    }
    if (!wifiActivityService.StartWifiActivityMonitoring(static_cast<uint8_t>(connectedChannel))) {
        monitorStatusMessage = Messages::Activity::MSG_START_FAILED + String(esp_err_to_name(wifiActivityService.GetLastError()));
        return;
    }
    monitoredChannel = connectedChannel;
    frameRateHistory.Clear();
    ++activityHistoryChangeCount;
    monitorStatusMessage = Messages::Activity::MSG_MONITORING_CONNECTED_CHANNEL;
}
void ActivityPage::StopActivityMonitoring() {
    wifiActivityService.StopWifiActivityMonitoring();
    monitorStatusMessage = wifiActivityService.GetLastError() == ESP_OK
                 ? Messages::Activity::MSG_STOPPED_LAST_SAMPLE
                 : String(Messages::Activity::MSG_STOP_ERROR) + esp_err_to_name(wifiActivityService.GetLastError());
}

#pragma endregion Actions

#pragma region Update

// Poll the monitor and refresh new samples
void ActivityPage::Update() {
    if (!wifiActivityService.IsRunning()) {
        return;
    }
    auto& wifiService = deviceState.GetWiFiService();
    if (!wifiService.IsConnected() || wifiService.GetRadioOperation() != RadioOperation::Idle ||
        WiFi.channel() != monitoredChannel) {
        StopActivityMonitoring();
        monitorStatusMessage = Messages::Activity::MSG_RADIO_CHANGED_RESTART_MONITOR;
        navigation.Refresh();
        return;
    }
    if (!wifiActivityService.SampleWifiActivity()) {
        return;
    }
    frameRateHistory.Append(wifiActivityService.GetLatestSample().Rate());
    ++activityHistoryChangeCount;
    navigation.Refresh();
}

#pragma endregion Update

#pragma region Rendering

void ActivityPage::DrawGraph(const Rect& area) {
    tft.fillRect(area.x, area.y, area.w, area.h, Colors::BG);
    const Rect plot{area.x + 48, area.y + 5, area.w - 51, area.h - 17};
    UI::LineGraphPoint points[CAPACITY]{};
    uint32_t peak = 1;
    for (size_t sampleIndex = 0; sampleIndex < frameRateHistory.Count(); ++sampleIndex) {
        const uint32_t value = frameRateHistory.At(sampleIndex);
        peak = std::max(peak, value);
        points[sampleIndex] = {value, true, Colors::Accent()};
    }
    const int64_t ticks[] = {0, static_cast<int64_t>(peak), peak / 2};
    UI::LineGraphStyle style;
    style.gridColor = Colors::PANEL;
    style.axisLabelWidth = 48;
    style.tickLabelOffsetY = 3;
    UI::DrawLineGraph(plot, {0, peak}, points, frameRateHistory.Count(), CAPACITY, ticks, peak > 1 ? 3 : 2, style);
    UI::label(String(Messages::Activity::MSG_LAST) + String(CAPACITY) +
                  Messages::Activity::MSG_SAMPLES_FRAMES_S,
              plot.x, plot.y + plot.h + 4, Colors::MUTED);
}
void ActivityPage::Render(Layout& layout) {
    const bool isMonitoringActive = wifiActivityService.IsRunning();
    const auto& sample = wifiActivityService.GetLatestSample();
    layout.Label(monitorStatusMessage, isMonitoringActive ? Colors::GREEN : Colors::MUTED, 1, 12);
    layout.Label(monitoredChannel ? String(WifiService::GetFrequencyBandName(monitoredChannel)) + Messages::Common::SEPARATOR_CHANNEL +
                               String(monitoredChannel)
                         : String(Messages::Activity::MSG_CONNECTED_CHANNEL_ONLY),
                 Colors::WHITE, 1, 12);
    layout.Label(frameRateHistory.Count() ? String(sample.Rate()) + Messages::Activity::MSG_FRAMES_S_RSSI +
                             (sample.Total() ? String(sample.averageRssiDbm) : String(Messages::Common::MSG_NO_VALUE))
                       : String(Messages::Activity::MSG_NO_FRAME_SAMPLE),
                 Colors::WHITE, 1, 12);
    const auto percentage = [&](uint32_t categoryFrameCount) {
        return sample.Total() ? uint64_t(categoryFrameCount) * 100 / sample.Total() : 0;
    };
    layout.Label(frameRateHistory.Count() ? Messages::Activity::MSG_MGMT + String((unsigned long)percentage(sample.managementFrameCount)) +
                             Messages::Activity::MSG_CTRL + String((unsigned long)percentage(sample.controlFrameCount)) +
                             Messages::Activity::MSG_DATA + String((unsigned long)percentage(sample.dataFrameCount)) +
                             Messages::Common::UNIT_PERCENT
                       : String(Messages::Activity::MSG_MGMT_CTRL_DATA),
                 Colors::WHITE, 1, 12);
    Rect graph;
    if (layout.Reserve(78, graph)) {
        layout.Custom(graph, "activity:" + String(activityHistoryChangeCount), [this, graph]() {
            DrawGraph(graph);
        });
    }
    layout.Label(Messages::Activity::MSG_OBSERVED_CALLBACKS_NOT_AIRTIME_OR_THROUGHPUT, Colors::MUTED, 1, 12);
    layout.Row(27)
        .Add(
            isMonitoringActive ? Messages::Common::MSG_STOP : Messages::Common::MSG_START,
            isMonitoringActive ? Colors::RED : Colors::GREEN,
            [this]() {
                if (wifiActivityService.IsRunning()) {
                    StopActivityMonitoring();
                } else {
                    StartActivityMonitoring();
                }
                navigation.Refresh();
            },
            2, isMonitoringActive ? UI::Icon::Stop : UI::Icon::Play)
        .Build();
}

#pragma endregion Rendering
