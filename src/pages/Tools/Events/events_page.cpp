#include "pages/Tools/Events/events_page.h"
#include "utils/Networking/network_format.h"
#include "TouchUI/core/text_utils.h"
#include "hardware/Devices/Devices.h"
#include "constants.h"
#include "app/navigation/navigation.h"
#include "TouchUI/components/layout.h"
#include "TouchUI/components/table.h"
#include "TouchUI/renderer/ui.h"

#pragma region Helpers

namespace {

    uint16_t EventColor(NetworkEventLog::Kind k) {
        using K = NetworkEventLog::Kind;
        return k == K::Disconnected || k == K::LostIP ? Colors::RED
               : k == K::Associated || k == K::GotIP  ? Colors::GREEN
                                                      : Colors::MUTED;
    }
    const char* ReasonText(uint16_t code) {
        switch (code) {
            case 2:
                return Messages::Events::MSG_AUTHENTICATION_EXPIRED;
            case 8:
                return Messages::Events::MSG_ASSOCIATION_LEAVE;
            case 15:
                return Messages::Events::MSG_TEXT_4_WAY_HANDSHAKE_TIMEOUT;
            case 200:
                return Messages::Events::MSG_BEACON_TIMEOUT;
            case 201:
                return Messages::Events::MSG_AP_NOT_FOUND;
            case 202:
                return Messages::Events::MSG_AUTHENTICATION_FAILED;
            case 203:
                return Messages::Events::MSG_ASSOCIATION_FAILED;
            case 204:
                return Messages::Events::MSG_HANDSHAKE_TIMEOUT;
            default:
                return Messages::Events::MSG_DRIVER_REASON_SEE_SDK;
        }
    }
}

#pragma endregion Helpers

#pragma region Lifecycle

EventsPage::EventsPage(Navigation& nav)
    : PageBase(nav, Page::Events, Messages::Events::MSG_EVENTS) {
}
// Start listening for WiFi events
void EventsPage::OnEnter() {
    networkEventLog.StartListeningForWifiEvents();
    currentView = View::List;
    eventList.Reset();
    networkEventLog.ReadEventHistory(eventHistorySnapshot);
}
// Stop listening when the page is closed
void EventsPage::OnExit() {
    networkEventLog.StopListeningAndClearEvents();
    eventHistorySnapshot = {};
    selectedEvent = {};
    currentView = View::List;
    eventList.Reset();
}
// Refresh when the event history changes
void EventsPage::Update() {
    if (currentView != View::List || networkEventLog.GetEventHistoryChangeCount() == eventHistorySnapshot.eventHistoryChangeCount) {
        return;
    }
    networkEventLog.ReadEventHistory(eventHistorySnapshot);
    eventList.Reset();
    navigation.Refresh();
}

#pragma endregion Lifecycle

#pragma region Rendering

void EventsPage::Render(Layout& layout) {
    if (currentView == View::ConfirmClear) {
        layout.Label(Messages::Events::MSG_CLEAR_ALL_NETWORK_EVENTS, Colors::WHITE, 2, 24);
        layout.Row(32)
            .Add(Messages::Common::MSG_CANCEL, Colors::PANEL,
                 [this]() {
                     HandleBack();
                 })
            .Add(Messages::Common::MSG_CLEAR, Colors::RED,
                 [this]() {
                     networkEventLog.ClearEventHistory();
                     currentView = View::List;
                     eventList.Reset();
                     networkEventLog.ReadEventHistory(eventHistorySnapshot);
                     navigation.Refresh();
                 })
            .Build();
        return;
    }
    if (currentView == View::Detail) {
        layout.Label(NetworkEventLog::GetEventTitle(selectedEvent.kind), EventColor(selectedEvent.kind), 2, 22);
        UI::Table::KeyValue(layout, Messages::Device::MSG_UPTIME, UI::FormatUptime(selectedEvent.seconds));
        layout.Label(UI::FormatDisplayText(NetworkEventLog::FormatEventDetails(selectedEvent), 48), Colors::WHITE, 1, 16);
        if (selectedEvent.kind == NetworkEventLog::Kind::Disconnected) {
            layout.Label(ReasonText(selectedEvent.reason), Colors::RED, 1, 16);
        }
        if (selectedEvent.kind == NetworkEventLog::Kind::Associated ||
            selectedEvent.kind == NetworkEventLog::Kind::Disconnected) {
            UI::Table::KeyValue(layout, Messages::Device::MSG_AP_BSSID,
                                NetworkFormat::MacAddress(selectedEvent.bssid));
        }
        layout.Button(Messages::Events::MSG_BACK_TO_EVENTS, 28, Colors::PANEL, [this]() {
            HandleBack();
        });
        return;
    }
    layout.Label(String(eventHistorySnapshot.storedEventCount) + "/" + String(NetworkEventLog::CAPACITY) +
                     Messages::Events::MSG_EVENTS_OVERWRITTEN + String(eventHistorySnapshot.overwrittenEventCount),
                 Colors::WHITE, 1, 12);
    layout.Label(Messages::Events::MSG_RECORDING_SINCE_BOOT_UPTIME_TIMESTAMPS, Colors::MUTED, 1, 12);

    eventList.ScheduleItems(layout, 120, eventHistorySnapshot.storedEventCount, [this](int eventIndex) {
        const auto& event = eventHistorySnapshot.eventEntries[eventIndex];
        UI::ListItem item;
        item.title = UI::FormatUptime(event.seconds) + " " + NetworkEventLog::GetEventTitle(event.kind);
        item.titleColor = EventColor(event.kind);
        item.subtitle = UI::FormatDisplayText(NetworkEventLog::FormatEventDetails(event), 48);
        item.trailingIcon = UI::Icon::Right;
        return item;
    }, false, Messages::Events::MSG_NO_EVENTS_YET);
    layout.Button(
        Messages::Events::MSG_CLEAR_HISTORY, 28, Colors::PANEL,
        [this]() {
            currentView = View::ConfirmClear;
            navigation.Refresh();
        },
        2, UI::Icon::Clear);
}

#pragma endregion Rendering

#pragma region Input

bool EventsPage::HandleTap(const Point& p) {
    if (currentView != View::List) {
        return false;
    }
    const int eventIndex = eventList.FindItemAt(p);
    if (eventIndex < 0 || eventIndex >= eventHistorySnapshot.storedEventCount) {
        return false;
    }
    selectedEvent = eventHistorySnapshot.eventEntries[eventIndex];
    currentView = View::Detail;
    navigation.Refresh();
    return true;
}
bool EventsPage::HandleSwipe(const Point& a, const Point& b) {
    if (currentView != View::List || !eventList.HandleSwipe(a, b)) {
        return false;
    }
    navigation.Refresh();
    return true;
}
bool EventsPage::HandleBack() {
    if (currentView == View::List) {
        return false;
    }
    currentView = View::List;
    networkEventLog.ReadEventHistory(eventHistorySnapshot);
    eventList.Reset();
    navigation.Refresh();
    return true;
}

#pragma endregion Input
