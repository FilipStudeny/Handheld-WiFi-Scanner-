#pragma once

#include "pages/Base/page_base.h"
#include "app/state/device_state.h"
#include "TouchUI/components/keyboard.h"

// Displays details and actions for the selected network
class WifiDetailsPage final : public PageBase {
public:
#pragma region Initialization

    WifiDetailsPage(Navigation& navigation, DeviceState& deviceState)
        : PageBase(navigation, Page::WifiDetails, Messages::WiFi::MSG_WIFI_DETAILS),
          wifiService(deviceState.GetWiFiService()), deviceState(deviceState) {}

#pragma endregion Initialization

#pragma region Lifecycle
    void OnEnter() override;
    void OnExit() override;
    void Update() override;
#pragma endregion Lifecycle

#pragma region Actions
    void PrepareNetwork(const WifiEntry& network, Page source);
#pragma endregion Actions

#pragma region Rendering
    void Render(Layout& layout) override;
#pragma endregion Rendering

#pragma region Input
    bool HandleTap(const Point& point) override;
    bool HandleBack() override;
#pragma endregion Input

private:
#pragma region State
    enum class View { Network, Password };
    WifiService& wifiService;
    DeviceState& deviceState;
    WifiEntry selectedNetwork;
    Page origin = Page::Wifi;
    View currentView = View::Network;
    Keyboard keyboard;
    String statusMessage;
    uint32_t displayedWifiSnapshotChangeCount = 0;
    uint32_t displayedWifiStateChangeCount = 0;
#pragma endregion State

#pragma region Actions
    void ShowView(View nextView);
    void ConnectUsingSavedPassword();
    void TryToConnectToSelectedNetwork();
    void DisconnectSelectedNetwork();
    void ShowConnectionProgress();
    void ForgetSelectedNetwork();
    void ConnectToSelectedNetwork();
    void OpenPasswordInput();
#pragma endregion Actions

#pragma region Helpers
    bool MatchesSelectedNetwork(const String& ssid, const String& bssid) const;
    bool IsSelectedConnected() const;
    bool IsSelectedTarget() const;
    bool IsSelectedRetryPending() const;
    const char* GetConnectionStatusText() const;
#pragma endregion Helpers

#pragma region Rendering
    void RenderNetworkDetails(Layout& layout);
    void RenderPassword(Layout& layout);
#pragma endregion Rendering
};
