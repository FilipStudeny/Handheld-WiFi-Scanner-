#include "app/ui/wifi_header/wifi_header.h"
#include "hardware/Devices/Devices.h"
#include "constants.h"

#include "app/state/device_state.h"
#include "TouchUI/renderer/ui.h"
#include "utils/Networking/signal_strength.h"

#pragma region WiFi Status

bool WifiHeader::IsConnected() const {
    return deviceState.IsWifiConnected();
}

int WifiHeader::GetSignalBars() const {
    if (!IsConnected()) {
        return 0;
    }

    const int signalStrengthDbm = deviceState.GetWifiState().info.rssi;

    return SignalStrength::Bars(signalStrengthDbm);
}

#pragma endregion WiFi Status

#pragma region Rendering

// Draw the current network name and signal bars
void WifiHeader::RenderWifiIndicator() {
    tft.fillRect(wifiIndicatorBounds.x, wifiIndicatorBounds.y, wifiIndicatorBounds.w, wifiIndicatorBounds.h,
                 Colors::PANEL);
    tft.drawFastHLine(wifiIndicatorBounds.x, HEIGHT - 1, wifiIndicatorBounds.w, Colors::Accent());

    const bool wifiConnected = IsConnected();
    displayedWifiConnected = wifiConnected;

    displayedNetworkSSID = wifiConnected ? deviceState.GetWifiState().info.ssid : String();

    displayedSignalBars = GetSignalBars();

    for (int barIndex = 0; barIndex < 4; ++barIndex) {
        const int barHeight = 4 + barIndex * 5;

        tft.fillRect(134 + barIndex * 5, 24 - barHeight, 3, barHeight,
                     barIndex < displayedSignalBars ? Colors::GREEN : Colors::MUTED);
    }

    const String networkName = UI::FormatDisplayText(displayedNetworkSSID, 13);

    UI::label(wifiConnected ? networkName : String(Messages::Common::MSG_OFFLINE),

              158, 4,

              wifiConnected ? Colors::GREEN : Colors::MUTED);

    if (wifiConnected) {
        UI::label(Messages::Common::MSG_WI_FI, 158, 17, Colors::MUTED);
    }
}

void WifiHeader::Render(const String& title, Action onBack, Action onWifi) {
    touchActions.Clear();

    touchActions.Add(wifiIndicatorBounds, std::move(onWifi));

    tft.fillRect(0, 0, DisplayConfig::SW, HEIGHT, Colors::PANEL);

    const String displayedTitle = UI::FitSingleLine(title, wifiIndicatorBounds.x - 16);

    UI::label(displayedTitle, 8, 11);

    RenderWifiIndicator();
    tft.drawFastHLine(0, HEIGHT - 1, DisplayConfig::SW, Colors::Accent());
    lastWifiSnapshotChangeCount = deviceState.GetWifiSnapshotChangeCount();

    if (onBack) {
        UI::button(backButtonBounds, Messages::Header::MSG_BACK, Colors::Accent(), 1, {}, UI::Icon::Back);
        touchActions.Add(backTouchBounds, std::move(onBack));
    }
}

#pragma endregion Rendering

#pragma region Update

void WifiHeader::Update() {
    const uint32_t wifiSnapshotChangeCount = deviceState.GetWifiSnapshotChangeCount();
    if (wifiSnapshotChangeCount == lastWifiSnapshotChangeCount) {
        return;
    }
    lastWifiSnapshotChangeCount = wifiSnapshotChangeCount;

    const String& currentWifiSSID = deviceState.GetWifiState().info.ssid;

    const int currentSignalBars = GetSignalBars();

    const bool wifiStatusChanged = IsConnected() != displayedWifiConnected ||
                                   currentWifiSSID != displayedNetworkSSID ||
                                   currentSignalBars != displayedSignalBars;

    // Redraw only the WiFi indicator if it changed
    if (wifiStatusChanged) {
        RenderWifiIndicator();
    }
}

#pragma endregion Update

#pragma region Touch Input

bool WifiHeader::HandleTap(const Point& touchPosition) {
    return touchActions.HandleTap(touchPosition);
}

#pragma endregion Touch Input
