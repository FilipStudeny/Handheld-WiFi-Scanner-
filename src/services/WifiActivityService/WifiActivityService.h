#pragma once

#include "types.h"
#include <Arduino.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/portmacro.h>

// Samples wireless frame activity
class WifiActivityService {
public:
    using Sample = WifiActivitySample;

    bool StartWifiActivityMonitoring(uint8_t channel);

    bool SampleWifiActivity();

    void StopWifiActivityMonitoring();
    void StopMonitoringAndClearSamples();
    bool IsRunning() const { return isMonitoring; }
    const Sample& GetLatestSample() const { return latestSample; }
    esp_err_t GetLastError() const { return lastDriverError; }

private:
    static portMUX_TYPE activityCounterMutex;

    static bool isAcceptingFrames;

    static uint32_t managementFrameCount;
    static uint32_t controlFrameCount;
    static uint32_t dataFrameCount;
    static int64_t totalFrameRssiDbm;

    static void OnWifiFrameReceived(void* buffer, wifi_promiscuous_pkt_type_t type);

    bool isMonitoring = false;
    uint32_t sampleStartedAtMs = 0;

    Sample latestSample{};

    esp_err_t lastDriverError = ESP_OK;

    wifi_promiscuous_filter_t previousFilter{};
    wifi_promiscuous_filter_t previousControlFilter{};
    static uint8_t selectedChannel;
    void RestoreFilters();
};
