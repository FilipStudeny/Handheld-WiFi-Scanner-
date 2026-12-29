#pragma once

#include "constants.h"

#include "pages/Base/page_base.h"
#include "app/state/device_state.h"
#include "services/ChannelAnalyzerService/ChannelAnalyzerService.h"
#include "TouchUI/components/list.h"

// Displays access points and channel usage
class ChannelPage final : public PageBase {
public:
    ChannelPage(Navigation& navigation, DeviceState& deviceState)
        : PageBase(navigation, Page::ChannelAnalyzer, Messages::Common::MSG_CHANNELS),
          wifiService(deviceState.GetWiFiService()), channelAnalyzer(wifiService) {}

    void OnEnter() override;
    void OnExit() override;
    void Update() override;
    void Render(Layout& layout) override;
    bool HandleSwipe(const Point& start, const Point& end) override;

private:
    using Band = ChannelAnalyzerService::Band;

    WifiService& wifiService;

    ChannelAnalyzerService channelAnalyzer;
    UI::List accessPointList{24};
    Band selectedBand = Band::GHz24;
    int channelRangeIndex = 0;
    bool isPageActive = false;

    bool scanRequested = false;
    bool showAccessPointList = false;
    uint32_t lastChannelScanResultsChangeCount = 0;

    void ResetPageState();

    void RequestChannelScan();

    void TryStartChannelScan();
    void SelectBand(Band newBand);
    void DrawChannelGraph(const Rect& area);
    void DrawAccessPointList(const Rect& area);
};
