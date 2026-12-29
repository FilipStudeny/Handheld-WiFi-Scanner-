#pragma once

#include "constants.h"
#include "pages/Base/page_base.h"
#include "app/state/device_state.h"
#include "TouchUI/components/list.h"

// Shared behavior for both WiFi network lists
class WifiNetworkPage : public PageBase {
public:
#pragma region Initialization

    WifiNetworkPage(Navigation& navigation, DeviceState& deviceState, Page id, const char* title)
        : PageBase(navigation, id, title),
          wifiService(deviceState.GetWiFiService()), deviceState(deviceState) {}

#pragma endregion Initialization

#pragma region Lifecycle
    void OnEnter() override;
    void OnExit() override;
    void Update() override;
#pragma endregion Lifecycle

#pragma region Rendering
    void Render(Layout& layout) override;
#pragma endregion Rendering

#pragma region Input
    bool HandleTap(const Point& point) override;
    bool HandleSwipe(const Point& start, const Point& end) override;
#pragma endregion Input

protected:
#pragma region List Hooks

    virtual void OnListEnter() {}
    virtual const std::vector<WifiEntry>& GetVisibleNetworks() const = 0;
    virtual void RenderListToolbar(Layout& layout) = 0;
    virtual const char* EmptyListMessage() const = 0;
    virtual UI::ListItem MakeListItem(const WifiEntry& network) const = 0;
    virtual bool HasMoreNetworks(int) const { return false; }
    void RefreshList();
    UI::ListItem MakeNetworkTitle(const WifiEntry& network, bool connected) const;
#pragma endregion List Hooks

#pragma region Shared State

    WifiService& wifiService;
    DeviceState& deviceState;

#pragma endregion Shared State

private:
#pragma region State
    UI::List networkList{28, UI::ListRowStyle::Rounded};

    uint32_t displayedRememberedNetworksChangeCount = 0;
    uint32_t displayedWifiStateChangeCount = 0;
    uint32_t displayedWifiSnapshotChangeCount = 0;
    uint32_t displayedScanResultsChangeCount = 0;
#pragma endregion State

#pragma region Actions
    void ScrollNetworkList(int rows);
#pragma endregion Actions

#pragma region Rendering
    void RenderNetworkListView(Layout& layout);
#pragma endregion Rendering
};
