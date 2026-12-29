#include "utils/Concurrency/critical_section.h"
#include "services/NetworkEventLog/NetworkEventLog.h"
#include "constants.h"
#include <esp_timer.h>
#include <cstring>
#include <algorithm>

#pragma region Initialization

// Register the WiFi event callback
void NetworkEventLog::StartListeningForWifiEvents() {
    if (isListeningForWifiEvents) {
        return;
    }
    uint32_t eventCaptureSessionId;
    {
        CriticalSection lock(eventHistoryMutex);
        eventHistory.Clear();
        overwrittenEventCount = 0;
        eventHistoryChangeCount = 0;
        isListeningForWifiEvents = true;
        eventCaptureSessionId = ++captureSessionId;
    }
    wifiEventSubscriptionId = WiFi.onEvent([this, eventCaptureSessionId](WiFiEvent_t event, WiFiEventInfo_t info) {
        HandleWifiEvent(event, info, eventCaptureSessionId);
    });
}

void NetworkEventLog::StopListeningAndClearEvents() {
    bool wasListening;
    {
        CriticalSection lock(eventHistoryMutex);
        wasListening = isListeningForWifiEvents;
        isListeningForWifiEvents = false;
        eventHistory.Clear();
        overwrittenEventCount = 0;
        eventHistoryChangeCount = 0;
    }

    if (wasListening) {
        WiFi.removeEvent(wifiEventSubscriptionId);
        wifiEventSubscriptionId = 0;
    }
}

#pragma endregion Initialization

namespace {

    template <typename WifiEventData>
    void CopyAccessPoint(NetworkEventEntry& entry, const WifiEventData& data) {
        memcpy(entry.ssid, data.ssid, std::min<size_t>(32, data.ssid_len));
        memcpy(entry.bssid, data.bssid, sizeof(entry.bssid));
    }
}

#pragma region Driver Events

// Convert driver events into log entries
void NetworkEventLog::HandleWifiEvent(WiFiEvent_t event, WiFiEventInfo_t info, uint32_t eventCaptureSessionId) {
    Entry entry{};

    entry.seconds = static_cast<uint64_t>(esp_timer_get_time()) / 1000000ULL;
    switch (event) {
        case ARDUINO_EVENT_WIFI_STA_START:
            entry.kind = Kind::Started;
            break;
        case ARDUINO_EVENT_WIFI_STA_STOP:
            entry.kind = Kind::Stopped;
            break;
        case ARDUINO_EVENT_WIFI_STA_CONNECTED: {
            entry.kind = Kind::Associated;

            const auto& data = info.wifi_sta_connected;
            CopyAccessPoint(entry, data);
            entry.channel = data.channel;
            break;
        }
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED: {
            entry.kind = Kind::Disconnected;

            const auto& data = info.wifi_sta_disconnected;
            CopyAccessPoint(entry, data);

            entry.reason = data.reason;
            break;
        }
        case ARDUINO_EVENT_WIFI_STA_GOT_IP:
            entry.kind = Kind::GotIP;

            entry.ipv4 = info.got_ip.ip_info.ip.addr;
            break;
        case ARDUINO_EVENT_WIFI_STA_LOST_IP:
            entry.kind = Kind::LostIP;
            break;
        default:
            return;
    }
    RecordEvent(entry, eventCaptureSessionId);
}

#pragma endregion Driver Events

#pragma region Event Buffer

// Add an event for the active capture session
void NetworkEventLog::RecordEvent(const Entry& entry, uint32_t eventCaptureSessionId) {
    CriticalSection lock(eventHistoryMutex);
    if (!isListeningForWifiEvents || eventCaptureSessionId != captureSessionId) {
        return;
    }
    if (eventHistory.Append(entry)) {
        ++overwrittenEventCount;
    }
    ++eventHistoryChangeCount;
}

void NetworkEventLog::ReadEventHistory(Snapshot& snapshot) {
    CriticalSection lock(eventHistoryMutex);
    for (auto& entry : snapshot.eventEntries) {
        entry = {};
    }
    snapshot.storedEventCount = eventHistory.Count();
    snapshot.eventHistoryChangeCount = eventHistoryChangeCount;
    snapshot.overwrittenEventCount = overwrittenEventCount;
    for (int eventIndex = 0; eventIndex < snapshot.storedEventCount; ++eventIndex) {
        snapshot.eventEntries[eventIndex] = eventHistory.Newest(eventIndex);
    }
}

uint32_t NetworkEventLog::GetEventHistoryChangeCount() {
    CriticalSection lock(eventHistoryMutex);
    return eventHistoryChangeCount;
}

void NetworkEventLog::ClearEventHistory() {
    CriticalSection lock(eventHistoryMutex);
    eventHistory.Clear();
    overwrittenEventCount = 0;
    ++eventHistoryChangeCount;
}

#pragma endregion Event Buffer

#pragma region Event Formatting

const char* NetworkEventLog::GetEventTitle(Kind kind) {
    switch (kind) {
        case Kind::Started:
            return Messages::Events::MSG_STATION_STARTED;
        case Kind::Stopped:
            return Messages::Events::MSG_STATION_STOPPED;
        case Kind::Associated:
            return Messages::Events::MSG_AP_ASSOCIATED;
        case Kind::Disconnected:
            return Messages::Common::MSG_DISCONNECTED;
        case Kind::GotIP:
            return Messages::Events::MSG_IPV4_ACQUIRED;
        case Kind::LostIP:
            return Messages::Events::MSG_IPV4_LOST;
    }
    return Messages::Events::MSG_UNKNOWN_EVENT;
}
String NetworkEventLog::FormatEventDetails(const Entry& entry) {
    switch (entry.kind) {
        case Kind::Associated:
            return String(entry.ssid) + Messages::Common::SEPARATOR_CHANNEL + String(entry.channel);
        case Kind::Disconnected:
            return Messages::Events::MSG_REASON + String(entry.reason) + Messages::Common::SEPARATOR_PIPE +
                   String(entry.ssid);
        case Kind::GotIP:
            return IPAddress(entry.ipv4).toString();
        default:
            return Messages::Events::MSG_STATION_INTERFACE;
    }
}

#pragma endregion Event Formatting
