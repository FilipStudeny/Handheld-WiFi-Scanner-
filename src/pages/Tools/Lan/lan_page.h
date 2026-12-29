#pragma once

#include "constants.h"
#include "pages/Base/page_base.h"
#include "services/LanDiscoveryService/LanDiscoveryService.h"
#include "TouchUI/components/list.h"

class DeviceState;
// Local network discovery screen
class LanPage final : public PageBase {
public:
    LanPage(Navigation& nav, DeviceState& state)
        : PageBase(nav, Page::Lan, Messages::Lan::MSG_LAN_DISCOVERY), deviceState(state) {}
    void OnEnter() override;
    void OnExit() override;
    void Render(Layout& layout) override;
    void Update() override;
    bool HandleTap(const Point& point) override;
    bool HandleSwipe(const Point& start, const Point& end) override;
    bool HandleBack() override;

private:
    DeviceState& deviceState;
    LanDiscoveryService lanDiscoveryService;
    UI::List discoveredHostList{30};
    int selectedHostIndex = -1;
    bool isResultsRefreshPending = false;
    uint32_t lastResultsRefreshAtMs = 0;
    uint32_t discoveryResultsChangeCount = 0;
    void StartLocalNetworkScan();
    void ClearNetworkScanResults();
    void RenderDetails(Layout& layout);
};
