#pragma once

#include "constants.h"

#include "pages/Base/page_base.h"
#include "app/state/device_state.h"
#include "services/PingService/PingService.h"
#include "app/ui/target_input/target_input.h"
#include "TouchUI/components/list.h"

// Displays ping results and statistics
class PingPage final : public PageBase {
public:
    PingPage(Navigation& navigation, DeviceState& deviceState)
        : PageBase(navigation, Page::Ping, Messages::Common::MSG_PING), deviceState(deviceState) {}

    void Render(Layout& layout) override;
    void Update() override;
    void OnEnter() override;
    void OnExit() override;
    bool HandleTap(const Point& point) override;
    bool HandleBack() override;
    bool HandleSwipe(const Point& start, const Point& end) override;

private:
    DeviceState& deviceState;

    PingService pingService;
    TargetInput targetInput;
    UI::List replyList{14, UI::ListRowStyle::Plain};
    bool followLatestReply = true;
    String targetHost = NetworkConfig::DEFAULT_PING_HOST;
    uint32_t packetCount = NetworkConfig::DEFAULT_PING_COUNT;
    bool isPageActive = false;
    bool wasWifiConnected = false;

    void OpenTargetInput();
    void StartPing();
    void ClearPingResults();
    void ResetPageState();
};
