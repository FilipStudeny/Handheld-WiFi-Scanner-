#pragma once

#include "utils/Containers/rolling_history.h"
#include "types.h"
#include <Arduino.h>
#include <WiFi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/portmacro.h>

// Stores recent events from the WiFi driver
class NetworkEventLog {
public:
    using Kind = NetworkEventKind;
    using Entry = NetworkEventEntry;
    enum { CAPACITY = NetworkConfig::EVENT_LOG_CAPACITY };
    using Snapshot = NetworkEventSnapshot;
    void StartListeningForWifiEvents();
    void StopListeningAndClearEvents();

    void ReadEventHistory(Snapshot& out);
    uint32_t GetEventHistoryChangeCount();

    void ClearEventHistory();
    static const char* GetEventTitle(Kind kind);

    static String FormatEventDetails(const Entry& entry);

private:
    portMUX_TYPE eventHistoryMutex = portMUX_INITIALIZER_UNLOCKED;

    RollingHistory<Entry, CAPACITY> eventHistory;
    uint32_t eventHistoryChangeCount = 0;
    uint32_t overwrittenEventCount = 0;
    bool isListeningForWifiEvents = false;
    wifi_event_id_t wifiEventSubscriptionId = 0;
    uint32_t captureSessionId = 0;

    void HandleWifiEvent(WiFiEvent_t event, WiFiEventInfo_t info, uint32_t eventCaptureSessionId);

    void RecordEvent(const Entry& entry, uint32_t eventCaptureSessionId);
};
