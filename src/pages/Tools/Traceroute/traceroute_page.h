#pragma once

#include "constants.h"
#include "pages/Base/page_base.h"
#include "app/state/device_state.h"
#include "services/TracerouteService/TracerouteService.h"
#include "app/ui/target_input/target_input.h"
#include "TouchUI/components/table.h"

// Displays network hops and probe results
class TraceroutePage final : public PageBase {
public:
    TraceroutePage(Navigation& navigation, DeviceState& deviceState)
        : PageBase(navigation, Page::Traceroute, Messages::Common::MSG_TRACEROUTE), deviceState(deviceState) {}
    void Render(Layout& layout) override;
    void OnEnter() override;
    void OnExit() override;
    void Update() override;
    bool HandleTap(const Point& point) override;
    bool HandleSwipe(const Point& start, const Point& end) override;
    bool HandleBack() override;

private:
    DeviceState& deviceState;
    TracerouteService tracerouteService;
    TargetInput targetInput;
    UI::Table hopList{14, {{20}, {45}, {35}}};
    String targetHost;
    bool isPageActive = false;
    bool followLatestHop = true;
    bool wasWifiConnected = false;
    void ResetPageState();
};
