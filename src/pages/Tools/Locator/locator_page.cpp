#include "pages/Tools/Locator/locator_page.h"
#include "TouchUI/graphs/line_graph.h"
#include "TouchUI/graphs/semicircular_graph.h"
#include "constants.h"
#include "hardware/Devices/Devices.h"
#include "app/state/device_state.h"
#include "app/navigation/navigation.h"
#include "TouchUI/components/layout.h"
#include "app/ui/signal_style.h"
#include "utils/Networking/wifi_scan_results.h"
#include <cstring>

#pragma region Lifecycle

LocatorPage::LocatorPage(Navigation& nav, DeviceState& state)
    : PageBase(nav, Page::Locator, Messages::Locator::MSG_AP_LOCATOR), wifiService(state.GetWiFiService()) {
}
void LocatorPage::OnEnter() {
    scanRequested = true;
    ScanNearbyNetworks();
}
void LocatorPage::OnExit() {
    CancelNearbyNetworkScan();
    std::vector<WifiEntry>().swap(discoveredAccessPoints);
    trackedAccessPoint = {};
    hasSelectedAccessPoint = false;
    isTrackingSignal = false;
    isScanInProgress = false;
    hasValidSignalSample = false;
    scanFailed = false;
    scanRequested = false;
    graphView = GraphView::Gauge;
    lastScanRequestAtMs = 0;
    lastSampleAtMs = 0;
    locatorDisplayChangeCount = 0;
    currentRssi = 0;
    smoothedRssi = 0;
    strongestSignalSample = {0, false};
    accessPointList.Reset();
    signalHistory.Clear();
}

#pragma endregion Lifecycle

#pragma region Actions

// Start a scan for nearby access points
void LocatorPage::ScanNearbyNetworks() {
    if (isScanInProgress) {
        return;
    }
    lastScanRequestAtMs = millis();
    if (wifiService.GetRadioOperation() != RadioOperation::Idle) {
        scanFailed = true;
        ++locatorDisplayChangeCount;
        return;
    }
    scanRequested = false;
    scanFailed = !wifiService.ScanAccessPointsForDiagnostics();
    isScanInProgress = !scanFailed;
    if (scanFailed) {
        wifiService.CancelDiagnosticAccessPointScan();
        ++locatorDisplayChangeCount;
    }
}
void LocatorPage::CancelNearbyNetworkScan() {
    scanRequested = false;
    if (isScanInProgress) {
        wifiService.CancelDiagnosticAccessPointScan();
    }
    isScanInProgress = false;
}

#pragma endregion Actions

#pragma region Update

// Store a signal reading for the selected access point
void LocatorPage::RecordSignalSample(bool found, int rssi) {
    if (found) {
        smoothedRssi = hasValidSignalSample ? (smoothedRssi * 3 + rssi) / 4 : rssi;
        currentRssi = rssi;
        if (!strongestSignalSample.valid || rssi > strongestSignalSample.dbm) {
            strongestSignalSample = {static_cast<int16_t>(rssi), true};
        }
    }
    hasValidSignalSample = found;

    signalHistory.Append({static_cast<int16_t>(found ? smoothedRssi : 0), found});
    lastSampleAtMs = millis();
    ++locatorDisplayChangeCount;
}
void LocatorPage::Update() {
    const uint32_t now = millis();
    bool refresh = false;
    if (scanRequested && wifiService.GetRadioOperation() == RadioOperation::Idle) {
        ScanNearbyNetworks();
        refresh = true;
    }
    if (isScanInProgress && wifiService.GetDiagnosticScanState() != ScanState::Running) {
        isScanInProgress = false;
        scanFailed = wifiService.GetDiagnosticScanState() != ScanState::Complete;
        const auto& results = wifiService.GetDiagnosticAccessPoints();
        if (hasSelectedAccessPoint) {
            const auto* matchingAccessPoint = WifiScanResults::FindAccessPointByBssid(results, trackedAccessPoint.bssid);
            if (!scanFailed && matchingAccessPoint) {
                trackedAccessPoint.channel = matchingAccessPoint->channel;
                RecordSignalSample(true, matchingAccessPoint->rssi);
            } else {
                RecordSignalSample(false, 0);
            }
        } else {
            discoveredAccessPoints.clear();
            if (!scanFailed) {
                discoveredAccessPoints = results;
                WifiScanResults::KeepStrongestNetworks(discoveredAccessPoints, WifiService::MAX_NETWORKS);
            }
            accessPointList.Reset();
            ++locatorDisplayChangeCount;
        }
        wifiService.CancelDiagnosticAccessPointScan();
        refresh = true;
    }
    if (hasSelectedAccessPoint && isTrackingSignal && !isScanInProgress) {

        if (wifiService.IsConnected() && wifiService.GetBSSID() == trackedAccessPoint.bssid &&
            wifiService.GetRadioOperation() == RadioOperation::Idle) {

            if (now - lastSampleAtMs >= NetworkConfig::LOCATOR_CONNECTED_SAMPLE_MS) {
                const int rssi = wifiService.GetRSSI();
                RecordSignalSample(rssi < 0, rssi);
                scanFailed = false;
                refresh = true;
            }
        } else if (now - lastScanRequestAtMs >= NetworkConfig::LOCATOR_SCAN_INTERVAL_MS &&
                   wifiService.GetRadioOperation() == RadioOperation::Idle) {
            ScanNearbyNetworks();
            refresh = true;
            if (scanFailed) {
                RecordSignalSample(false, 0);
            }
        }
    }
    if (refresh) {
        navigation.Refresh();
    }
}

#pragma endregion Update

#pragma region Rendering

void LocatorPage::DrawGraph(const Rect& area) {
    tft.fillRect(area.x, area.y, area.w, area.h, Colors::BG);
    const Rect plot{area.x + 27, area.y + 5, area.w - 29, area.h - 17};
    UI::LineGraphPoint points[CAPACITY]{};
    for (size_t sampleIndex = 0; sampleIndex < signalHistory.Count(); ++sampleIndex) {
        const auto& sample = signalHistory.At(sampleIndex);
        points[sampleIndex] = {sample.dbm, sample.valid, UI::SignalColor(sample.dbm)};
    }
    constexpr int64_t ticks[] = {-30, -50, -70, -90};
    UI::LineGraphStyle style;
    style.gridColor = Colors::PANEL;
    style.axisLabelWidth = 27;
    style.tickLabelOffsetY = 3;
    style.gapMarkerOffset = 0;
    style.gapMarkerHeight = 3;
    UI::DrawLineGraph(plot, {SignalStrength::GRAPH_MIN_DBM, SignalStrength::GRAPH_MAX_DBM}, points, signalHistory.Count(),
                      CAPACITY, ticks, 4, style);
    UI::label(Messages::Locator::MSG_SAMPLES_VARIABLE_INTERVAL, plot.x, plot.y + plot.h + 4, Colors::MUTED);
}

// Show the strength of the selected signal
void LocatorPage::DrawGauge(const Rect& area) {
    tft.fillRect(area.x, area.y, area.w, area.h, Colors::BG);
    const int cx = area.x + area.w / 2;
    const Rect arc{cx - 90, area.y + 4, 181, 91};
    constexpr UI::GraphColorBand bands[] = {{SignalStrength::GRAPH_MIN_DBM, Colors::RED},
                                            {SignalStrength::FAIR_DBM, Colors::FAIR_SIGNAL_COLOR},
                                            {SignalStrength::GOOD_DBM, Colors::GREEN}};
    UI::SemicircularGraphStyle style;
    style.activeColor = Colors::RED;
    style.bands = bands;
    style.bandCount = sizeof(bands) / sizeof(bands[0]);
    UI::DrawSemicircularGraph(arc, {SignalStrength::GRAPH_MIN_DBM, SignalStrength::GRAPH_MAX_DBM}, smoothedRssi,
                              hasValidSignalSample, style);
    UI::CenterLabel(area, hasValidSignalSample ? String(smoothedRssi) : String(Messages::Common::MSG_NO_VALUE), area.y + 36,
                    Colors::WHITE, 4);
    UI::CenterLabel(area, Messages::Signal::MSG_DBM, area.y + 74, Colors::MUTED);
    UI::CenterLabel(area, hasValidSignalSample ? SignalStrength::Quality(smoothedRssi) : Messages::Signal::MSG_NO_SIGNAL_SAMPLE,
                    area.y + 101, hasValidSignalSample ? UI::SignalColor(smoothedRssi) : Colors::MUTED);
    UI::label(String(SignalStrength::GRAPH_MIN_DBM), cx - 102, area.y + 101, Colors::MUTED);
    UI::label(String(SignalStrength::GRAPH_MAX_DBM), cx + 81, area.y + 101, Colors::MUTED);
}
void LocatorPage::Render(Layout& layout) {
    if (!hasSelectedAccessPoint) {
        layout.Button(
            isScanInProgress ? Messages::Common::MSG_SCANNING_IN_PROGRESS : Messages::Locator::MSG_SCAN_ACCESS_POINTS,
            28, Colors::PANEL,
            [this]() {
                ScanNearbyNetworks();
                navigation.Refresh();
            },
            2, UI::Icon::Scan);
        layout.Label(isScanInProgress ? String(Messages::Locator::MSG_SCANNING_NEARBY_APS)
                     : scanFailed
                         ? String(Messages::Locator::MSG_SCAN_FAILED_OR_RADIO_BUSY_RETRY)
                         : String(Messages::Locator::MSG_SELECT_AP_STRONGEST) +
                               String(WifiService::MAX_NETWORKS) + Messages::Locator::MSG_CLOSE_PAREN,
                     scanFailed ? Colors::RED : Colors::MUTED, 1, 12);

        accessPointList.ScheduleItems(layout, 144, isScanInProgress ? 0 : static_cast<int>(discoveredAccessPoints.size()), [this](int accessPointIndex) {
            const auto& ap = discoveredAccessPoints[accessPointIndex];
            UI::ListItem item;
            item.title = UI::FormatDisplayText(ap.ssid.length() ? ap.ssid :
                                              String(Messages::Locator::MSG_HIDDEN_AP), 32);
            item.trailing = String(ap.rssi) + Messages::Common::UNIT_DBM;
            item.trailingColor = UI::SignalColor(ap.rssi);
            item.titleColor = item.trailingColor;
            item.subtitle = ap.bssid + Messages::Common::SEPARATOR_CHANNEL + String(ap.channel);
            return item;
        });
        return;
    }
    Rect identity;
    if (layout.Reserve(26, identity)) {
        const String name = UI::FormatDisplayText(
            trackedAccessPoint.ssid.length() ? trackedAccessPoint.ssid : String(Messages::Locator::MSG_HIDDEN_AP), 25);
        const String detail = trackedAccessPoint.bssid + Messages::Common::SEPARATOR_PIPE +
                              WifiService::GetFrequencyBandName(trackedAccessPoint.channel) + Messages::Common::SEPARATOR_CHANNEL +
                              String(trackedAccessPoint.channel);
        layout.Custom(identity, "apidentity:" + name + ":" + detail, [identity, name, detail]() {
            tft.fillRect(identity.x, identity.y, identity.w, identity.h, Colors::BG);
            UI::CenterLabel(identity, name, identity.y, Colors::WHITE, 2);
            UI::CenterLabel(identity, detail, identity.y + 18, Colors::MUTED);
        });
    }

    Rect display;
    if (layout.Reserve(116, display)) {
        const String key = graphView == GraphView::History
                               ? "apgraph:" + String(locatorDisplayChangeCount)
                               : "apgauge:" + String(hasValidSignalSample) + ":" + String(hasValidSignalSample ? smoothedRssi : 0);
        layout.Custom(
            display, key,
            [this, display]() {
                if (graphView == GraphView::History) {
                    DrawGraph(display);
                } else {
                    DrawGauge(display);
                }
            },
            [this]() {
                graphView = graphView == GraphView::History ? GraphView::Gauge : GraphView::History;
                navigation.Refresh();
            });
    }

    Rect status;
    if (layout.Reserve(20, status)) {
        const String best = strongestSignalSample.valid ? String(strongestSignalSample.dbm) + Messages::Common::UNIT_DBM
                                            : String(Messages::Common::MSG_NO_VALUE);
        const String state =
            !isTrackingSignal     ? String(Messages::Common::MSG_PAUSED)
            : isScanInProgress   ? String(Messages::Common::MSG_SCANNING_IN_PROGRESS)
            : scanFailed ? String(Messages::Locator::MSG_SCAN_FAILED)
            : hasValidSignalSample      ? String(Messages::Locator::MSG_LIVE) + String(currentRssi) + Messages::Common::UNIT_DBM
                         : String(Messages::Locator::MSG_WAITING_FOR_AP);
        const String hint = graphView == GraphView::History ? Messages::Locator::MSG_TAP_GRAPH_FOR_GAUGE
                                                            : Messages::Locator::MSG_TAP_GAUGE_FOR_HISTORY;
        layout.Custom(status, "apstatus:" + best + ":" + state + ":" + hint, [status, best, state, hint]() {
            tft.fillRect(status.x, status.y, status.w, status.h, Colors::BG);
            UI::label(Messages::Locator::MSG_BEST + best, status.x, status.y, Colors::WHITE);
            UI::label(state, status.x + status.w - static_cast<int>(state.length()) * 6, status.y,
                      Colors::MUTED);
            UI::CenterLabel(status, hint, status.y + 11, Colors::MUTED);
        });
    }
    layout.Row(26)
        .Add(
            isTrackingSignal ? Messages::Common::MSG_PAUSE : Messages::Common::MSG_RESUME, Colors::PANEL,
            [this]() {
                isTrackingSignal = !isTrackingSignal;
                if (!isTrackingSignal) {
                    CancelNearbyNetworkScan();
                } else {
                    lastScanRequestAtMs = millis() - NetworkConfig::LOCATOR_SCAN_INTERVAL_MS;
                }
                navigation.Refresh();
            },
            2, isTrackingSignal ? UI::Icon::Pause : UI::Icon::Play)
        .Add(
            Messages::Locator::MSG_SELECT_AP, Colors::PANEL,
            [this]() {
                HandleBack();
            },
            2, UI::Icon::Back)
        .Build();
}

#pragma endregion Rendering

#pragma region Input

bool LocatorPage::HandleTap(const Point& p) {
    if (hasSelectedAccessPoint || isScanInProgress) {
        return false;
    }
    const int accessPointIndex = accessPointList.FindItemAt(p);
    if (accessPointIndex < 0 || accessPointIndex >= static_cast<int>(discoveredAccessPoints.size())) {
        return false;
    }
    trackedAccessPoint = discoveredAccessPoints[accessPointIndex];
    hasSelectedAccessPoint = true;
    isTrackingSignal = true;
    graphView = GraphView::Gauge;
    scanFailed = false;
    signalHistory.Clear();
    strongestSignalSample = {0, false};
    hasValidSignalSample = false;
    RecordSignalSample(true, trackedAccessPoint.rssi);
    lastScanRequestAtMs = millis() - NetworkConfig::LOCATOR_SCAN_INTERVAL_MS;
    navigation.Refresh();
    return true;
}
bool LocatorPage::HandleSwipe(const Point& a, const Point& b) {
    if (hasSelectedAccessPoint || isScanInProgress || !accessPointList.HandleSwipe(a, b)) {
        return false;
    }
    navigation.Refresh();
    return true;
}
bool LocatorPage::HandleBack() {
    if (!hasSelectedAccessPoint) {
        return false;
    }
    isTrackingSignal = false;
    hasSelectedAccessPoint = false;
    CancelNearbyNetworkScan();
    accessPointList.Reset();
    ++locatorDisplayChangeCount;
    navigation.Refresh();
    return true;
}

#pragma endregion Input
