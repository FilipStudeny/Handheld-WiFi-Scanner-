#include "services/WifiService/WifiService.h"
#include "constants.h"
#include "utils/Networking/network_format.h"

#include <algorithm>
#include <utility>
#include <cstring>
#include <cctype>
#include <esp_wifi.h>

#pragma region Lifecycle

bool WifiService::Initialize() {

    WiFi.persistent(false);

    const bool ready = WiFi.mode(WIFI_STA);

    // Use the service reconnect policy instead of the driver
    WiFi.setAutoReconnect(false);

    lastDriverStatus = WiFi.status();

    connectionState = IsConnected() ? ConnectionState::Connected : ConnectionState::Idle;

    credentialStore.Initialize();
    RefreshRememberedNetworks();
    if (const auto* lastConnectedNetwork = credentialStore.GetLastConnectedNetwork()) {
        reconnectSSID = lastConnectedNetwork->ssid;

        reconnectScheduledAtMs = millis() - reconnectDelayMs;
    }
    ++wifiStateChangeCount;

    return ready;
}

// Poll scan results and connection status
void WifiService::UpdateWifiState() {
    if (IsScanning()) {
        const int16_t result = WiFi.scanComplete();

        if (result != WIFI_SCAN_RUNNING) {
            FinishNetworkScan(result);
        }
    }

    CheckConnectionStatus();
    TryToReconnect();
}

#pragma endregion Lifecycle

#pragma region State Getters

bool WifiService::IsScanning() const {
    return radioOperation == RadioOperation::Scanning;
}

bool WifiService::IsConnecting() const {
    return radioOperation == RadioOperation::Connecting;
}

bool WifiService::IsConnected() const {
    return WiFi.status() == WL_CONNECTED;
}

ScanState WifiService::GetScanState() const {
    return scanState;
}

RadioOperation WifiService::GetRadioOperation() const {
    return radioOperation;
}

ConnectionState WifiService::GetConnectionState() const {
    return connectionState;
}

wl_status_t WifiService::GetConnectionStatus() const {
    return WiFi.status();
}

const std::vector<WifiEntry>& WifiService::GetScannedNetworks() const {
    return scannedNetworks;
}

int WifiService::GetDiscoveredNetworkCount() const {
    return discoveredNetworkCount;
}

uint32_t WifiService::GetWifiStateChangeCount() const {
    return wifiStateChangeCount;
}

uint32_t WifiService::GetScanResultsChangeCount() const {
    return scanResultsChangeCount;
}

#pragma endregion State Getters

#pragma region Connection Information

String WifiService::GetSSID() const {
    return IsConnected() ? WiFi.SSID() : String();
}

String WifiService::GetBSSID() const {
    return IsConnected() ? WiFi.BSSIDstr() : String();
}

int32_t WifiService::GetRSSI() const {
    return IsConnected() ? WiFi.RSSI() : 0;
}

IPAddress WifiService::GetIPAddress() const {
    return IsConnected() ? WiFi.localIP() : IPAddress();
}

// Collect information about the active connection
WifiConnectionInfo WifiService::GetConnectionInfo() const {
    WifiConnectionInfo info;

    info.mac = WiFi.macAddress();

    if (!IsConnected()) {
        return info;
    }

    info.ssid = WiFi.SSID();

    info.bssid = WiFi.BSSIDstr();

    info.rssi = WiFi.RSSI();

    info.channel = WiFi.channel();

    info.ip = WiFi.localIP();
    info.gateway = WiFi.gatewayIP();
    info.subnet = WiFi.subnetMask();
    info.dns = WiFi.dnsIP();

    return info;
}

bool WifiService::GetConnectedNetwork(WifiEntry& network) const {
    if (!IsConnected()) {
        return false;
    }

    wifi_ap_record_t record{};
    if (esp_wifi_sta_get_ap_info(&record) != ESP_OK) {
        return false;
    }

    WifiEntry entry;

    char ssid[33]{};
    std::memcpy(ssid, record.ssid, sizeof(ssid) - 1);
    entry.ssid = ssid;
    entry.bssid = NetworkFormat::MacAddress(record.bssid);
    entry.rssi = record.rssi;
    entry.channel = record.primary;
    entry.auth = record.authmode;
    std::memcpy(entry.address, record.bssid, sizeof(entry.address));

    if (!IsConnected() || WiFi.BSSIDstr() != entry.bssid || WiFi.SSID() != entry.ssid) {
        return false;
    }

    network = entry;
    return true;
}

#pragma endregion Connection Information

#pragma region Configuration Getters

bool WifiService::IsAutoReconnectEnabled() const {
    return autoReconnectEnabled;
}

wifi_mode_t WifiService::GetMode() const {
    return WiFi.getMode();
}

uint32_t WifiService::GetConnectionTimeout() const {
    return connectionTimeoutMs;
}

#pragma endregion Configuration Getters

#pragma region Configuration Setters

void WifiService::SetAutoReconnect(bool enabled) {
    autoReconnectEnabled = enabled;
    if (enabled) {
        ResetReconnectDelay();
    }
    ++wifiStateChangeCount;
}

bool WifiService::SetMode(wifi_mode_t mode) {
    if (radioOperation != RadioOperation::Idle) {
        return false;
    }

    return WiFi.mode(mode);
}

void WifiService::SetConnectionTimeout(uint32_t timeoutMs) {
    connectionTimeoutMs = timeoutMs ? timeoutMs : 1;
}

#pragma endregion Configuration Setters

#pragma region Network Information Helpers

const char* WifiService::GetAuthenticationName(wifi_auth_mode_t auth) {
    switch (auth) {
        case WIFI_AUTH_OPEN:
            return Messages::WiFi::MSG_OPEN;

        case WIFI_AUTH_WEP:
            return Messages::WiFi::MSG_WEP;

        case WIFI_AUTH_WPA_PSK:
            return Messages::WiFi::MSG_WPA;

        case WIFI_AUTH_WPA2_PSK:
            return Messages::WiFi::MSG_WPA2;

        case WIFI_AUTH_WPA_WPA2_PSK:
            return Messages::WiFi::MSG_WPA_WPA2;

        case WIFI_AUTH_WPA2_ENTERPRISE:
            return Messages::WiFi::MSG_ENTERPRISE;

        case WIFI_AUTH_WPA3_PSK:
            return Messages::WiFi::MSG_WPA3;

        case WIFI_AUTH_WPA2_WPA3_PSK:
            return Messages::WiFi::MSG_WPA2_WPA3;

        default:
            return Messages::Common::MSG_OTHER;
    }
}

bool WifiService::SupportsPassword(wifi_auth_mode_t auth) {
    return auth == WIFI_AUTH_WPA_PSK || auth == WIFI_AUTH_WPA2_PSK || auth == WIFI_AUTH_WPA_WPA2_PSK ||
           auth == WIFI_AUTH_WPA3_PSK || auth == WIFI_AUTH_WPA2_WPA3_PSK;
}

bool WifiService::IsPasswordValid(const String& password) {
    if (password.length() >= 8 && password.length() <= 63) {
        return true;
    }

    if (password.length() != 64) {
        return false;
    }

    for (unsigned int passwordCharacterIndex = 0; passwordCharacterIndex < password.length(); ++passwordCharacterIndex) {
        if (!std::isxdigit(static_cast<unsigned char>(password[passwordCharacterIndex]))) {
            return false;
        }
    }

    return true;
}

const char* WifiService::GetFrequencyBandName(int32_t channel) {
    if (channel >= 1 && channel <= 14) {
        return Messages::Common::MSG_BAND_24_GHZ;
    }

    if (channel > 14) {
        return Messages::Common::MSG_BAND_5_GHZ;
    }

    return Messages::Common::MSG_UNKNOWN;
}

#pragma endregion Network Information Helpers
