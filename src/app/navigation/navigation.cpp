#include "app/navigation/navigation.h"
#include "hardware/Devices/Devices.h"
#include "constants.h"

#include "app/state/device_state.h"

#pragma region Initialization

Navigation::Navigation(DeviceState& deviceState)
    : deviceState(deviceState), header(deviceState),

      bodyLayout(Rect{0, WifiHeader::HEIGHT, DisplayConfig::SW, DisplayConfig::SH - WifiHeader::HEIGHT}),

      homePage(*this), settingsPage(*this), wifiPage(*this, deviceState),
      wifiRememberedPage(*this, deviceState),
      wifiDetailsPage(*this, deviceState), devicePage(*this, deviceState),
      toolsPage(*this), pingPage(*this, deviceState), signalPage(*this, deviceState),
      traceroutePage(*this, deviceState), dnsPage(*this, deviceState), channelPage(*this, deviceState),
      tcpPage(*this, deviceState), healthPage(*this, deviceState), subnetPage(*this, deviceState),
      lanPage(*this, deviceState), locatorPage(*this, deviceState), activityPage(*this, deviceState),
      eventsPage(*this),

      registeredPages{&homePage,   &settingsPage,   &wifiPage,    &devicePage,   &toolsPage, &pingPage,
                      &signalPage, &traceroutePage, &dnsPage,     &channelPage,  &tcpPage,   &healthPage,
                      &subnetPage, &lanPage,        &locatorPage, &activityPage, &eventsPage, &wifiRememberedPage,
                      &wifiDetailsPage} {
    pageHistory.reserve(sizeof(registeredPages) / sizeof(registeredPages[0]));
}

PageBase* Navigation::FindRegisteredPage(Page id) const {
    for (auto* page : registeredPages) {
        if (page->Id() == id) {
            return page;
        }
    }

    return nullptr;
}

#pragma endregion Initialization

#pragma region Page Navigation

// Open a registered page and update history
void Navigation::Open(Page id) {
    if (isTransitioning) {
        return;
    }

    PageBase* destination = FindRegisteredPage(id);

    if (!destination || !CanOpen(id)) {
        return;
    }

    if (destination == activePage) {
        Repaint();

        return;
    }

    if (id == Page::Home) {
        pageHistory.clear();
    } else if (activePage) {
        if (pageHistory.size() == sizeof(registeredPages) / sizeof(registeredPages[0])) {
            pageHistory.erase(pageHistory.begin());
        }
        pageHistory.push_back(activePage);
    }

    ActivatePage(*destination);
}

void Navigation::OpenWifiNetwork(const WifiEntry& network, Page source) {
    if (isTransitioning || Current() != source ||
        (source != Page::Wifi && source != Page::WifiRemembered)) {
        return;
    }
    wifiDetailsPage.PrepareNetwork(network, source);
    Open(Page::WifiDetails);
}

void Navigation::OpenWifiDetails() {
    if (isTransitioning || Current() == Page::WifiDetails) {
        return;
    }

    WifiEntry network;
    if (!deviceState.GetWiFiService().GetConnectedNetwork(network)) {
        Open(Page::Wifi);
        return;
    }

    wifiDetailsPage.PrepareNetwork(network, Current());
    Open(Page::WifiDetails);
}

// Return to the previous available page
void Navigation::Back() {
    if (isTransitioning || !activePage) {
        return;
    }

    if (activePage->HandleBack()) {
        return;
    }

    if (!CanGoBack()) {
        return;
    }

    while (!pageHistory.empty()) {
        PageBase* destination = pageHistory.back();
        pageHistory.pop_back();
        if (CanOpen(destination->Id())) {
            ActivatePage(*destination);
            return;
        }
    }

    ActivatePage(homePage);
}

// Run page exit and entry hooks
void Navigation::ActivatePage(PageBase& page) {
    isTransitioning = true;

    if (activePage) {
        activePage->OnExit();
    }

    activePage = &page;

    activePage->OnEnter();

    RepaintActivePage();

    isTransitioning = false;
}

// Refresh the current page without clearing the display
void Navigation::Refresh() {
    if (!activePage || isTransitioning) {
        return;
    }

    isTransitioning = true;

    deviceState.RefreshWifiState();
    header.Update();
    RenderActivePageBody();
    isTransitioning = false;
}

void Navigation::Repaint() {
    if (!activePage || isTransitioning) {
        return;
    }
    isTransitioning = true;
    RepaintActivePage();
    isTransitioning = false;
}

// Clear the display and reset the layout cache
void Navigation::RepaintActivePage() {

    deviceState.RefreshWifiState();
    tft.fillScreen(Colors::BG);

    bodyLayout.Reset();

    WifiHeader::Action backAction;

    if (CanGoBack()) {
        backAction = [this]() {
            Back();
        };
    }

    header.Render(activePage->Title(), backAction, [this]() {
        OpenWifiDetails();
    });

    RenderActivePageBody();
}

void Navigation::RenderActivePageBody() {

    bodyLayout.Begin();
    activePage->Render(bodyLayout);
    bodyLayout.Commit();
}

Page Navigation::Current() const {
    return activePage ? activePage->Id() : Page::Home;
}

bool Navigation::CanGoBack() const {
    return !pageHistory.empty();
}

// Require a connection for online tools
bool Navigation::CanOpen(Page page) const {
    switch (page) {
        case Page::Ping:
        case Page::Traceroute:
        case Page::Dns:
        case Page::Tcp:
        case Page::Health:
        case Page::Lan:
        case Page::Activity:
        case Page::Signal:
            return deviceState.IsWifiConnected() && deviceState.GetWiFiService().IsConnected();
        default:
            return true;
    }
}

// Return to the tools menu if a connection is lost
bool Navigation::RedirectUnavailableTool() {
    if (!activePage) {
        return false;
    }

    const Page id = activePage->Id();
    if (id == Page::Signal || id == Page::Activity || CanOpen(id)) {
        return false;
    }

    for (size_t historyIndex = pageHistory.size(); historyIndex > 0; --historyIndex) {
        if (pageHistory[historyIndex - 1] == &toolsPage) {
            pageHistory.resize(historyIndex - 1);
            ActivatePage(toolsPage);
            return true;
        }
    }

    if (pageHistory.empty()) {
        pageHistory.push_back(&homePage);
    }
    ActivatePage(toolsPage);
    return true;
}

#pragma endregion Page Navigation

#pragma region Update

void Navigation::Update() {
    if (!activePage || isTransitioning) {
        return;
    }

    if (RedirectUnavailableTool()) {
        return;
    }

    header.Update();

    activePage->Update();
}

#pragma endregion Update

#pragma region Input

bool Navigation::HandleTap(const Point& touchPosition) {
    if (!activePage || isTransitioning) {
        return false;
    }

    if (RedirectUnavailableTool()) {
        return true;
    }

    if (header.HandleTap(touchPosition) || bodyLayout.HandleTap(touchPosition)) {
        return true;
    }

    return activePage->HandleTap(touchPosition);
}

bool Navigation::HandleSwipe(const Point& start, const Point& end) {
    if (!activePage || isTransitioning) {
        return false;
    }
    if (RedirectUnavailableTool()) {
        return true;
    }
    return activePage->HandleSwipe(start, end);
}

#pragma endregion Input
