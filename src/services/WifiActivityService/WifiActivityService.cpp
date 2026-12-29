#include "utils/Concurrency/critical_section.h"
#include "services/WifiActivityService/WifiActivityService.h"

#pragma region Callback State

portMUX_TYPE WifiActivityService::activityCounterMutex = portMUX_INITIALIZER_UNLOCKED;
bool WifiActivityService::isAcceptingFrames = false;
uint32_t WifiActivityService::managementFrameCount = 0;
uint32_t WifiActivityService::controlFrameCount = 0;
uint32_t WifiActivityService::dataFrameCount = 0;
int64_t WifiActivityService::totalFrameRssiDbm = 0;
uint8_t WifiActivityService::selectedChannel = 0;

#pragma endregion Callback State

#pragma region Driver Callback

// Count frames received by the WiFi driver
void WifiActivityService::OnWifiFrameReceived(void* buffer, wifi_promiscuous_pkt_type_t type) {
    if (!buffer || (type != WIFI_PKT_MGMT && type != WIFI_PKT_CTRL && type != WIFI_PKT_DATA)) {
        return;
    }

    const auto* packet = static_cast<const wifi_promiscuous_pkt_t*>(buffer);

    const int rssi = packet->rx_ctrl.rssi;

    const uint8_t channel = packet->rx_ctrl.channel;

    {
        CriticalSection lock(activityCounterMutex);
        if (isAcceptingFrames && channel == selectedChannel) {
            if (type == WIFI_PKT_MGMT) {
                ++managementFrameCount;
            } else if (type == WIFI_PKT_CTRL) {
                ++controlFrameCount;
            } else {
                ++dataFrameCount;
            }
            totalFrameRssiDbm += rssi;
        }
    }
}

#pragma endregion Driver Callback

#pragma region Initialization

bool WifiActivityService::StartWifiActivityMonitoring(uint8_t channel) {
    if (isMonitoring) {
        return true;
    }
    bool isPromiscuousModeEnabled = false;

    lastDriverError = esp_wifi_get_promiscuous(&isPromiscuousModeEnabled);
    if (lastDriverError != ESP_OK) {
        return false;
    }
    if (isPromiscuousModeEnabled || !channel) {
        lastDriverError = ESP_ERR_INVALID_STATE;
        return false;
    }

    if ((lastDriverError = esp_wifi_get_promiscuous_filter(&previousFilter)) != ESP_OK) {
        return false;
    }

    if ((lastDriverError = esp_wifi_get_promiscuous_ctrl_filter(&previousControlFilter)) != ESP_OK) {
        return false;
    }
    wifi_promiscuous_filter_t filter{};
    filter.filter_mask =
        WIFI_PROMIS_FILTER_MASK_MGMT | WIFI_PROMIS_FILTER_MASK_CTRL | WIFI_PROMIS_FILTER_MASK_DATA;
    wifi_promiscuous_filter_t control{};
    control.filter_mask = WIFI_PROMIS_CTRL_FILTER_MASK_ALL;

    if ((lastDriverError = esp_wifi_set_promiscuous_filter(&filter)) != ESP_OK) {
        return false;
    }

    if ((lastDriverError = esp_wifi_set_promiscuous_ctrl_filter(&control)) != ESP_OK ||
        (lastDriverError = esp_wifi_set_promiscuous_rx_cb(OnWifiFrameReceived)) != ESP_OK) {

        RestoreFilters();
        return false;
    }
    {
        CriticalSection lock(activityCounterMutex);
        managementFrameCount = 0;
        controlFrameCount = 0;
        dataFrameCount = 0;
        totalFrameRssiDbm = 0;
        selectedChannel = channel;
        isAcceptingFrames = true;
    }
    sampleStartedAtMs = millis();
    latestSample = Sample{};

    lastDriverError = esp_wifi_set_promiscuous(true);
    if (lastDriverError != ESP_OK) {
        {
            CriticalSection lock(activityCounterMutex);
            isAcceptingFrames = false;
        }

        esp_wifi_set_promiscuous_rx_cb(nullptr);

        RestoreFilters();
        return false;
    }
    isMonitoring = true;
    return true;
}

#pragma endregion Initialization

#pragma region Sampling

// Collect frame counts for the sample period
bool WifiActivityService::SampleWifiActivity() {
    if (!isMonitoring) {
        return false;
    }
    uint32_t currentTimeMs = millis();
    uint32_t sampleElapsedMs = currentTimeMs - sampleStartedAtMs;
    if (sampleElapsedMs < NetworkConfig::ACTIVITY_SAMPLE_MS) {
        return false;
    }
    int64_t sampleRssiSum;
    {
        CriticalSection lock(activityCounterMutex);
        latestSample.managementFrameCount = managementFrameCount;
        latestSample.controlFrameCount = controlFrameCount;
        latestSample.dataFrameCount = dataFrameCount;
        sampleRssiSum = totalFrameRssiDbm;
        managementFrameCount = 0;
        controlFrameCount = 0;
        dataFrameCount = 0;
        totalFrameRssiDbm = 0;
    }
    latestSample.sampleDurationMs = sampleElapsedMs;

    latestSample.averageRssiDbm = latestSample.Total() ? sampleRssiSum / latestSample.Total() : 0;
    sampleStartedAtMs = currentTimeMs;
    return true;
}

#pragma endregion Sampling

#pragma region Cleanup

// Stop frame capture and restore radio settings
void WifiActivityService::StopWifiActivityMonitoring() {
    {
        CriticalSection lock(activityCounterMutex);
        isAcceptingFrames = false;
        managementFrameCount = 0;
        controlFrameCount = 0;
        dataFrameCount = 0;
        totalFrameRssiDbm = 0;
        selectedChannel = 0;
    }
    if (isMonitoring) {
        lastDriverError = esp_wifi_set_promiscuous(false);
        esp_wifi_set_promiscuous_rx_cb(nullptr);
        RestoreFilters();
    }
    isMonitoring = false;
}

void WifiActivityService::StopMonitoringAndClearSamples() {
    StopWifiActivityMonitoring();
    sampleStartedAtMs = 0;
    latestSample = {};
    lastDriverError = ESP_OK;
    previousFilter = {};
    previousControlFilter = {};
}

void WifiActivityService::RestoreFilters() {
    esp_wifi_set_promiscuous_filter(&previousFilter);
    esp_wifi_set_promiscuous_ctrl_filter(&previousControlFilter);
}

#pragma endregion Cleanup
