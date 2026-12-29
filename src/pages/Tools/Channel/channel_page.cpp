#include "pages/Tools/Channel/channel_page.h"
#include "hardware/Devices/Devices.h"
#include "constants.h"

#include "app/navigation/navigation.h"
#include "TouchUI/components/layout.h"
#include "app/ui/signal_style.h"
#include "TouchUI/graphs/bar_graph.h"
#include <algorithm>

#pragma region Lifecycle

void ChannelPage::ResetPageState() {
    channelAnalyzer.CancelChannelScan();
    scanRequested = false;
    showAccessPointList = false;
    selectedBand = Band::GHz24;
    channelRangeIndex = 0;
    accessPointList.Reset();
    lastChannelScanResultsChangeCount = channelAnalyzer.GetChannelScanResultsChangeCount();
}

void ChannelPage::OnEnter() {
    ResetPageState();
    isPageActive = true;
    RequestChannelScan();
}

void ChannelPage::OnExit() {
    isPageActive = false;
    ResetPageState();
}

// Wait until the WiFi radio is available
void ChannelPage::TryStartChannelScan() {
    if (!isPageActive || !scanRequested || wifiService.GetRadioOperation() != RadioOperation::Idle) {
        return;
    }
    scanRequested = false;
    channelAnalyzer.ScanChannels();
    accessPointList.Reset();
}

void ChannelPage::RequestChannelScan() {
    if (!isPageActive || channelAnalyzer.GetScanState() == ScanState::Running) {
        return;
    }
    scanRequested = true;
    TryStartChannelScan();
}

void ChannelPage::Update() {
    if (!isPageActive) {
        return;
    }
    const bool waiting = scanRequested;
    TryStartChannelScan();
    const auto channelScanResultsChangeCount = channelAnalyzer.GetChannelScanResultsChangeCount();
    if (channelScanResultsChangeCount != lastChannelScanResultsChangeCount || waiting != scanRequested) {
        lastChannelScanResultsChangeCount = channelScanResultsChangeCount;
        navigation.Refresh();
    }
}

#pragma endregion Lifecycle

#pragma region Rendering

void ChannelPage::SelectBand(Band newBand) {
    selectedBand = newBand;
    channelRangeIndex = 0;
    accessPointList.Reset();
    navigation.Refresh();
}

void ChannelPage::Render(Layout& layout) {
    const auto diagnosticScanState = channelAnalyzer.GetScanState();
    const bool isChannelScanPendingOrRunning = scanRequested || diagnosticScanState == ScanState::Running;
    layout.Row(
        24,
        {{Messages::Common::MSG_BAND_24_GHZ, selectedBand == Band::GHz24 ? Colors::Accent() : Colors::PANEL,
          [this]() {
              SelectBand(Band::GHz24);
          },
          2, UI::Icon::Wifi},
         {Messages::Common::MSG_BAND_5_GHZ, selectedBand == Band::GHz5 ? Colors::Accent() : Colors::PANEL,
          [this]() {
              SelectBand(Band::GHz5);
          },
          2, UI::Icon::Wifi},
         {isChannelScanPendingOrRunning ? Messages::Common::MSG_SCANNING_IN_PROGRESS : Messages::Common::MSG_SCAN,
          isChannelScanPendingOrRunning ? Colors::PANEL : Colors::GREEN,
          [this]() {
              RequestChannelScan();
              navigation.Refresh();
          },
          2, UI::Icon::Scan}});
    auto controls = layout.Row(22);
    controls.Add(
        showAccessPointList ? Messages::Channel::MSG_SHOW_GRAPH : Messages::Channel::MSG_SHOW_AP_LIST,
        Colors::PANEL,
        [this]() {
            showAccessPointList = !showAccessPointList;
            accessPointList.Reset();
            navigation.Refresh();
        },
        2, showAccessPointList ? UI::Icon::Graph : UI::Icon::List);
    if (selectedBand == Band::GHz5 && !showAccessPointList) {
        controls.Add(
            Messages::Channel::MSG_NEXT_RANGE, Colors::PANEL,
            [this]() {
                channelRangeIndex =
                    (channelRangeIndex + 1) % ChannelAnalyzerService::GetChannelGroupCount(selectedBand);
                navigation.Refresh();
            },
            2, UI::Icon::Right);
    }
    controls.Build();

    String scanStatusMessage;
    if (scanRequested) {
        scanStatusMessage = Messages::Channel::MSG_WAITING_FOR_WIFI_RADIO;
    } else if (diagnosticScanState == ScanState::Running) {
        scanStatusMessage = Messages::Channel::MSG_SCANNING_NEARBY_ACCESS_POINTS;
    } else if (diagnosticScanState == ScanState::Failed) {
        scanStatusMessage = Messages::Channel::MSG_SCAN_FAILED_TAP_SCAN_TO_RETRY;
    } else if (diagnosticScanState == ScanState::Complete) {
        scanStatusMessage = String(channelAnalyzer.GetAccessPointCount(selectedBand)) + Messages::Channel::MSG_APS +
                 String(channelAnalyzer.GetReadableNetworkCount()) + Messages::Channel::MSG_TOTAL;

        if (channelAnalyzer.GetDiscoveredNetworkCount() > channelAnalyzer.GetReadableNetworkCount()) {
            scanStatusMessage += Messages::Channel::MSG_PARTIAL;
        }
    } else {
        scanStatusMessage = Messages::Channel::MSG_TAP_SCAN;
    }
    layout.Label(scanStatusMessage, diagnosticScanState == ScanState::Failed ? Colors::RED : Colors::WHITE, 1, 12);

    Rect area;
    if (!layout.Reserve(120, area)) {
        return;
    }
    const int accessPointCount = channelAnalyzer.GetAccessPointCount(selectedBand);
    accessPointList.SetItems(area, showAccessPointList && diagnosticScanState == ScanState::Complete ? accessPointCount : 0);
    const String key = String("channels:") + String(channelAnalyzer.GetChannelScanResultsChangeCount()) + ":" +
                       String(static_cast<int>(selectedBand)) + ":" + String(channelRangeIndex) + ":" +
                       String(showAccessPointList ? 1 : 0) + ":" + String(accessPointList.FirstVisibleIndex()) + ":" +
                       String(scanRequested ? 1 : 0);
    layout.Custom(area, key, [this, area]() {
        if (scanRequested || channelAnalyzer.GetScanState() != ScanState::Complete) {
            tft.fillRect(area.x, area.y, area.w, area.h, Colors::BG);
            UI::label(Messages::Channel::MSG_NO_SCAN_RESULTS_YET, area.x + 4, area.y + 10, Colors::MUTED, 1);
        } else if (showAccessPointList) {
            DrawAccessPointList(area);
        } else {
            DrawChannelGraph(area);
        }
    });
}

// Draw channel usage for the selected band
void ChannelPage::DrawChannelGraph(const Rect& area) {
    tft.fillRect(area.x, area.y, area.w, area.h, Colors::BG);
    int channelNumbers[14]{};
    const int channelCount = ChannelAnalyzerService::GetChannelsInGroup(selectedBand, channelRangeIndex, channelNumbers);
    if (!channelCount) {
        return;
    }
    UI::BarGraphItem channelBars[14]{};
    int maximumAccessPointCount = 1;
    for (int channelIndex = 0; channelIndex < channelCount; ++channelIndex) {
        const auto channelStatistics = channelAnalyzer.GetChannelStatistics(channelNumbers[channelIndex]);
        maximumAccessPointCount = std::max(maximumAccessPointCount, channelStatistics.accessPointCount);
        channelBars[channelIndex] = {channelStatistics.accessPointCount, UI::SignalColor(channelStatistics.strongestRssiDbm), String(channelStatistics.channelNumber)};
    }
    const Rect plot{area.x, area.y + 17, area.w, area.h - 44};
    UI::label(String(Messages::Channel::MSG_AP_COUNT_CH) + String(channelNumbers[0]) + Messages::Common::MSG_DASH +
                  String(channelNumbers[channelCount - 1]),
              area.x, area.y, Colors::MUTED);
    UI::DrawBarGraph(plot, channelBars, channelCount, maximumAccessPointCount);
    UI::label(Messages::Channel::MSG_STRONG, area.x, area.y + area.h - 12, Colors::GREEN);
    UI::label(Messages::Common::MSG_FAIR, area.x + 48, area.y + area.h - 12, Colors::FAIR_SIGNAL_COLOR);
    UI::label(Messages::Common::MSG_WEAK, area.x + 84, area.y + area.h - 12, Colors::RED);
    UI::label(Messages::Channel::MSG_TEXT_0_NOT_SEEN, area.x + 126, area.y + area.h - 12, Colors::MUTED);
}

void ChannelPage::DrawAccessPointList(const Rect& area) {
    const int accessPointCount = channelAnalyzer.GetAccessPointCount(selectedBand);
    accessPointList.RenderItems(area, accessPointCount, [this](int accessPointIndex) {
        const auto* accessPoint = channelAnalyzer.GetAccessPoint(selectedBand, accessPointIndex);
        UI::ListItem item;
        if (!accessPoint) {
            return item;
        }
        item.title = accessPoint->ssid.length() ? UI::FormatDisplayText(accessPoint->ssid, 30)
                                       : String(Messages::Common::MSG_HIDDEN);
        item.subtitle = String(Messages::Channel::MSG_CH) + String(accessPoint->channel) +
                        Messages::Common::SEPARATOR_PIPE + accessPoint->bssid;
        item.trailing = String(accessPoint->rssi) + Messages::Common::UNIT_DBM;
        item.trailingColor = UI::SignalColor(accessPoint->rssi);
        return item;
    }, Messages::Channel::MSG_NO_APS_DETECTED_IN_THIS_BAND);
}

#pragma endregion Rendering

#pragma region Input

bool ChannelPage::HandleSwipe(const Point& start, const Point& end) {
    if (!isPageActive || !showAccessPointList || !accessPointList.HandleSwipe(start, end)) {
        return false;
    }
    navigation.Refresh();
    return true;
}

#pragma endregion Input
