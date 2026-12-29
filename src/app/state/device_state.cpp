#include "app/state/device_state.h"

#pragma region Snapshot Comparison

namespace {
    bool HaveSameConnectionInfo(const WifiConnectionInfo& a, const WifiConnectionInfo& b) {
        return a.ssid == b.ssid && a.bssid == b.bssid && a.mac == b.mac && a.rssi == b.rssi &&
               a.channel == b.channel && a.ip == b.ip && a.gateway == b.gateway && a.subnet == b.subnet &&
               a.dns == b.dns;
    }

    // Compare the new snapshot with the previous one
    bool HaveSameWifiState(const WifiDeviceState& a, const WifiDeviceState& b) {
        return a.scan == b.scan && a.radio == b.radio && a.connection == b.connection &&
               a.status == b.status && a.connected == b.connected && a.scanResultsChangeCount == b.scanResultsChangeCount &&
               HaveSameConnectionInfo(a.info, b.info);
    }
}

#pragma endregion Snapshot Comparison

#pragma region Update

void DeviceState::RefreshWifiState(bool force) {
    const uint32_t nowMs = millis();
    const uint32_t wifiStateChangeCount = wifiService.GetWifiStateChangeCount();

    // Skip sampling if the state is still fresh
    if (!force && hasSampledWifiState && wifiStateChangeCount == lastWifiStateChangeCount &&
        nowMs - lastSampleAtMs < WIFI_SAMPLE_INTERVAL_MS) {
        return;
    }

    lastWifiStateChangeCount = wifiStateChangeCount;
    lastSampleAtMs = nowMs;
    hasSampledWifiState = true;

    WifiDeviceState sampledState{};
    sampledState.scan = wifiService.GetScanState();
    sampledState.radio = wifiService.GetRadioOperation();
    sampledState.connection = wifiService.GetConnectionState();
    sampledState.status = wifiService.GetConnectionStatus();
    sampledState.connected = sampledState.status == WL_CONNECTED;
    sampledState.scanResultsChangeCount = wifiService.GetScanResultsChangeCount();

    if (sampledState.connected) {
        sampledState.info = wifiService.GetConnectionInfo();
    }

    sampledState.status = wifiService.GetConnectionStatus();
    if (sampledState.status != WL_CONNECTED) {
        sampledState.connected = false;
        sampledState.info = WifiConnectionInfo{};
    } else if (!sampledState.connected) {
        hasSampledWifiState = false;
        return;
    }

    // Notify consumers only when the snapshot changes
    if (!HaveSameWifiState(wifiState, sampledState)) {
        wifiState = sampledState;
        ++wifiSnapshotChangeCount;
    }
}

#pragma endregion Update
