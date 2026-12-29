#pragma once

#include "types.h"

#include "services/WifiService/WifiService.h"

// Shared snapshot of the device connection state
class DeviceState {
public:
    explicit DeviceState(WifiService& wifiService) : wifiService(wifiService) {}

    WifiService& GetWiFiService() { return wifiService; }
    const WifiService& GetWiFiService() const { return wifiService; }

    void RefreshWifiState(bool force = false);

    const WifiDeviceState& GetWifiState() const { return wifiState; }

    bool IsWifiConnected() const { return wifiState.connected; }

    const WifiConnectionInfo* GetActiveConnection() const { return IsWifiConnected() ? &wifiState.info : nullptr; }

    uint32_t GetWifiSnapshotChangeCount() const { return wifiSnapshotChangeCount; }

private:
    static constexpr uint32_t WIFI_SAMPLE_INTERVAL_MS = NetworkConfig::WIFI_STATE_SAMPLE_MS;

    WifiService& wifiService;
    WifiDeviceState wifiState{};
    uint32_t wifiSnapshotChangeCount = 0;
    uint32_t lastWifiStateChangeCount = 0;

    uint32_t lastSampleAtMs = 0;

    bool hasSampledWifiState = false;
};
