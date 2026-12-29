#pragma once

#include <vector>

#include "pages/Base/page_base.h"

#include "pages/Home/home_page.h"
#include "pages/Settings/settings_page.h"
#include "pages/WiFi/Scan/wifi_scan_page.h"
#include "pages/WiFi/Remembered/wifi_remembered_page.h"
#include "pages/WiFi/Details/wifi_details_page.h"
#include "pages/Device/device_page.h"
#include "pages/Tools/Menu/tools_page.h"
#include "pages/Tools/Ping/ping_page.h"
#include "pages/Tools/Signal/signal_page.h"
#include "pages/Tools/Traceroute/traceroute_page.h"
#include "pages/Tools/Dns/dns_page.h"
#include "pages/Tools/Channel/channel_page.h"
#include "pages/Tools/Tcp/tcp_page.h"
#include "pages/Tools/Health/health_page.h"
#include "pages/Tools/Subnet/subnet_page.h"
#include "pages/Tools/Lan/lan_page.h"
#include "pages/Tools/Locator/locator_page.h"
#include "pages/Tools/Activity/activity_page.h"
#include "pages/Tools/Events/events_page.h"

#include "app/ui/wifi_header/wifi_header.h"
#include "TouchUI/components/layout.h"

class DeviceState;

// Manages the active page and navigation history
class Navigation {
public:

#pragma region Initialization

    explicit Navigation(DeviceState& deviceState);

    Navigation(const Navigation&) = delete;
    Navigation& operator=(const Navigation&) = delete;

    Navigation(Navigation&&) = delete;
    Navigation& operator=(Navigation&&) = delete;

#pragma endregion Initialization

#pragma region Page Navigation

    void Open(Page page);
    void OpenWifiNetwork(const WifiEntry& network, Page source);
    void OpenWifiDetails();
    void Back();
    void Refresh();
    void Repaint();

#pragma endregion Page Navigation

#pragma region Page Queries

    Page Current() const;
    bool CanGoBack() const;
    bool CanOpen(Page page) const;

#pragma endregion Page Queries

#pragma region Update

    void Update();

#pragma endregion Update

#pragma region Input

    bool HandleTap(const Point& touchPosition);

    bool HandleSwipe(const Point& start, const Point& end);

#pragma endregion Input

private:

#pragma region Shared UI

    DeviceState& deviceState;
    WifiHeader header;
    Layout bodyLayout;

#pragma endregion Shared UI

#pragma region Page Instances

    HomePage homePage;
    SettingsPage settingsPage;
    WifiScanPage wifiPage;
    WifiRememberedPage wifiRememberedPage;
    WifiDetailsPage wifiDetailsPage;

    DevicePage devicePage;

    ToolsPage toolsPage;
    PingPage pingPage;
    SignalPage signalPage;

    TraceroutePage traceroutePage;
    DnsPage dnsPage;

    ChannelPage channelPage;

    TcpPage tcpPage;
    HealthPage healthPage;
    SubnetPage subnetPage;
    LanPage lanPage;

    LocatorPage locatorPage;
    ActivityPage activityPage;
    EventsPage eventsPage;

    PageBase* const registeredPages[19];

#pragma endregion Page Instances

#pragma region Navigation State

    PageBase* activePage = nullptr;

    std::vector<PageBase*> pageHistory;

    bool isTransitioning = false;

#pragma endregion Navigation State

#pragma region Navigation Helpers

    PageBase* FindRegisteredPage(Page id) const;

    bool RedirectUnavailableTool();
    void ActivatePage(PageBase& page);

    void RepaintActivePage();
    void RenderActivePageBody();

#pragma endregion Navigation Helpers
};
