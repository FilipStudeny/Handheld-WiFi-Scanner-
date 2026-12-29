#include "pages/Tools/Signal/signal_page.h"
#include <Arduino.h>
#include "constants.h"

#include "app/navigation/navigation.h"
#include "TouchUI/components/layout.h"
#include "TouchUI/renderer/ui.h"
#include "app/ui/signal_style.h"
#include "TouchUI/graphs/line_graph.h"
#include "hardware/Devices/Devices.h"

#pragma region Helpers

namespace {
    const String EMPTY_SSID;
}

#pragma endregion Helpers

#pragma region Lifecycle

void SignalPage::StartSampling() {
    const auto* connection = deviceState.GetActiveConnection();
    signalService.StartSignalSampling(millis(), connection != nullptr, connection ? connection->ssid : EMPTY_SSID,
                        connection ? connection->rssi : 0);
}

// Record the current signal strength when due
bool SignalPage::RecordSignalSample() {
    const auto* connection = deviceState.GetActiveConnection();
    return signalService.SampleSignalIfDue(millis(), connection != nullptr, connection ? connection->ssid : EMPTY_SSID,
                                connection ? connection->rssi : 0);
}

void SignalPage::OnEnter() {
    signalService.StopSamplingAndClearHistory();
    isPageActive = true;
    StartSampling();
    wasWifiConnected = deviceState.IsWifiConnected();
}

void SignalPage::OnExit() {
    isPageActive = false;
    signalService.StopSamplingAndClearHistory();
    wasWifiConnected = false;
}

void SignalPage::Update() {
    if (!isPageActive) {
        return;
    }
    const bool connected = deviceState.IsWifiConnected();
    const bool changed = RecordSignalSample();
    const bool refresh = changed || connected != wasWifiConnected;
    wasWifiConnected = connected;
    if (refresh && navigation.Current() == Page::Signal) {
        navigation.Refresh();
    }
}

#pragma endregion Lifecycle

#pragma region Rendering

// Plot the stored signal readings
void SignalPage::DrawHistory(const Rect& area) {
    tft.fillRect(area.x, area.y, area.w, area.h, Colors::BG);
    const Rect plot{area.x + 30, area.y + 5, area.w - 32, area.h - 28};
    UI::LineGraphPoint points[SignalService::CAPACITY]{};
    const size_t signalSampleCount = signalService.GetSampleCount();
    for (size_t sampleIndex = 0; sampleIndex < signalSampleCount; ++sampleIndex) {
        const auto sample = signalService.GetSample(sampleIndex);
        points[sampleIndex] = {sample.dbm, sample.valid, UI::SignalColor(sample.dbm)};
    }
    constexpr int64_t ticks[] = {-30, -50, -70, -90, -100};
    UI::LineGraphStyle style;
    style.axisLabelWidth = 30;
    style.verticalGridStep = 10;
    style.gapMarkerHeight = 3;
    UI::DrawLineGraph(plot, {SignalStrength::GRAPH_MIN_DBM, SignalStrength::GRAPH_MAX_DBM}, points, signalSampleCount,
                      SignalService::CAPACITY, ticks, 5, style);

    const int bottom = plot.y + plot.h - 1;
    const uint32_t historyMs = (SignalService::CAPACITY - 1) * SignalService::INTERVAL_MS;
    UI::label(String(Messages::Common::MSG_DASH) + String(historyMs / 1000.0f, historyMs % 1000 ? 3 : 0) +
                  Messages::Signal::MSG_HISTORY_SECONDS,
              plot.x, bottom + 6, Colors::MUTED);
    UI::label(Messages::Signal::MSG_HISTORY_END, plot.x + plot.w - 19, bottom + 6, Colors::MUTED);
    UI::label(Messages::Signal::MSG_HISTORY_LEGEND, plot.x, bottom + 15, Colors::MUTED);
}

void SignalPage::Render(Layout& layout) {
    const bool connected = deviceState.IsWifiConnected();
    const bool running = signalService.IsSampling();
    const auto last =
        signalService.GetSampleCount() ? signalService.GetSample(signalService.GetSampleCount() - 1) : SignalService::Sample{0, false};
    const auto signalStatistics = signalService.GetStatistics();

    String network = signalService.GetSampledSSID();
    if (!network.length()) {
        network = Messages::Signal::MSG_NO_NETWORK;
    }
    const String state = !running    ? Messages::Common::MSG_PAUSED
                         : connected ? Messages::Signal::MSG_LIVE
                                     : Messages::Common::MSG_OFFLINE;

    layout.Label(state + Messages::Common::SEPARATOR_LABEL + network,
                 !running    ? Colors::MUTED
                 : connected ? Colors::WHITE
                             : Colors::RED,
                 1, 12);

    const bool showLast = last.valid && (!running || connected);
    const String value =
        showLast ? String(last.dbm) + Messages::Common::UNIT_DBM_SPACE + SignalStrength::Quality(last.dbm)
                 : String(Messages::Signal::MSG_NO_RSSI_VALUE);
    const String range =
        signalStatistics.validSampleCount ? String(signalStatistics.minimumRssiDbm) + "/" + String(signalStatistics.AverageDbm()) + "/" + String(signalStatistics.maximumRssiDbm)
                    : String(Messages::Common::MSG_NO_RANGE);
    layout.Label(String(running ? Messages::Signal::MSG_NOW : Messages::Signal::MSG_LAST) + value +
                     Messages::Common::SEPARATOR_PIPE + range,
                 showLast ? UI::SignalColor(last.dbm) : Colors::MUTED, 1, 12);

    Rect graph;
    if (layout.Reserve(126, graph)) {
        layout.Custom(graph, "signal:" + String(signalService.GetSignalHistoryChangeCount()), [this, graph]() {
            DrawHistory(graph);
        });
    }

    layout.Row(24, {{running ? Messages::Common::MSG_PAUSE : Messages::Common::MSG_RESUME, Colors::PANEL,
                     [this]() {
                         if (signalService.IsSampling()) {
                             signalService.PauseSignalSampling();
                         } else {
                             StartSampling();
                         }
                         navigation.Refresh();
                     },
                     2, running ? UI::Icon::Pause : UI::Icon::Play},
                    {Messages::Common::MSG_CLEAR, Colors::PANEL,
                     [this]() {
                         signalService.ClearSignalHistory();
                         RecordSignalSample();
                         navigation.Refresh();
                     },
                     2, UI::Icon::Clear},
                    {Messages::Common::MSG_WIFI, Colors::PANEL,
                     [this]() {
                         navigation.Open(Page::Wifi);
                     },
                     2, UI::Icon::Wifi}});
}

#pragma endregion Rendering
