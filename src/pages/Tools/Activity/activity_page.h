#pragma once

#include "utils/Containers/rolling_history.h"
#include "pages/Base/page_base.h"
#include "services/WifiActivityService/WifiActivityService.h"

class DeviceState;
// Displays WiFi frame activity
class ActivityPage final : public PageBase {
public:
    ActivityPage(Navigation& nav, DeviceState& deviceState);
    void OnEnter() override;
    void OnExit() override;
    void Update() override;
    void Render(Layout& layout) override;

private:
    DeviceState& deviceState;
    WifiActivityService wifiActivityService;
    String monitorStatusMessage;
    uint8_t monitoredChannel = 0;
    enum { CAPACITY = NetworkConfig::ACTIVITY_HISTORY_CAPACITY };

    RollingHistory<uint32_t, CAPACITY> frameRateHistory;
    uint32_t activityHistoryChangeCount = 0;
    void StartActivityMonitoring();
    void StopActivityMonitoring();
    void DrawGraph(const Rect& area);
};
