#pragma once

#include "utils/Containers/rolling_history.h"
#include "pages/Base/page_base.h"
#include "TouchUI/components/list.h"
#include "services/WifiService/WifiService.h"

class DeviceState;
// Tracks signal strength for a selected access point
class LocatorPage final : public PageBase {
public:
    LocatorPage(Navigation& nav, DeviceState& state);
    void OnEnter() override;

    void OnExit() override;
    void Update() override;
    void Render(Layout& layout) override;
    bool HandleTap(const Point& p) override;
    bool HandleSwipe(const Point& a, const Point& b) override;
    bool HandleBack() override;

private:
    WifiService& wifiService;
    UI::List accessPointList{30};
    std::vector<WifiEntry> discoveredAccessPoints;
    WifiEntry trackedAccessPoint{};

    bool hasSelectedAccessPoint = false;
    bool isTrackingSignal = false;
    bool isScanInProgress = false;

    bool hasValidSignalSample = false;
    bool scanFailed = false;
    bool scanRequested = false;
    enum class GraphView { Gauge, History };
    GraphView graphView = GraphView::Gauge;

    uint32_t lastScanRequestAtMs = 0;
    uint32_t lastSampleAtMs = 0;
    uint32_t locatorDisplayChangeCount = 0;
    int currentRssi = 0;
    int smoothedRssi = 0;
    SignalSample strongestSignalSample{0, false};
    enum { CAPACITY = NetworkConfig::LOCATOR_HISTORY_CAPACITY };

    RollingHistory<SignalSample, CAPACITY> signalHistory;

    void ScanNearbyNetworks();
    void CancelNearbyNetworkScan();
    void RecordSignalSample(bool found, int rssi);
    void DrawGraph(const Rect& area);
    void DrawGauge(const Rect& area);
};
