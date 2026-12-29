#pragma once

#include <Arduino.h>
#include <functional>

#include "types.h"
#include "TouchUI/renderer/ui.h"

class DeviceState;

// Shared page header with connection status
class WifiHeader {
public:
    using Action = UI::Action;

    static constexpr int HEIGHT = 30;

    explicit WifiHeader(DeviceState& deviceState) : deviceState(deviceState) {}

    void Render(const String& title, Action onBack = nullptr, Action onWifi = nullptr);

    void Update();

    bool HandleTap(const Point& touchPosition);

private:
    DeviceState& deviceState;

    const Rect wifiIndicatorBounds{128, 0, 116, HEIGHT};

    const Rect backButtonBounds{249, 3, 66, 24};

    const Rect backTouchBounds{244, 0, 76, HEIGHT};

    String displayedNetworkSSID;

    int displayedSignalBars = -1;

    bool displayedWifiConnected = false;
    uint32_t lastWifiSnapshotChangeCount = 0;

    UI::ActionList touchActions;

    bool IsConnected() const;
    int GetSignalBars() const;

    void RenderWifiIndicator();
};
