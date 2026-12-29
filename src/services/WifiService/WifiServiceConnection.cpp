#include "services/WifiService/WifiService.h"
#include "constants.h"

#include <algorithm>
#include <utility>
#include <cstring>
#include <cctype>
#include <esp_wifi.h>

#pragma region Connection

#pragma region Connection Setup

bool WifiService::ConnectToNetwork(const String& ssid, const String& password) {
    return TryToConnect(ssid, password, 0, nullptr, String(),
                                  password.length() ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN);
}

bool WifiService::ConnectToNetwork(const WifiEntry& network, const String& password) {
    if (network.auth != WIFI_AUTH_OPEN && !SupportsPassword(network.auth)) {
        return false;
    }

    if (network.auth != WIFI_AUTH_OPEN && !IsPasswordValid(password)) {
        return false;
    }

    return TryToConnect(network.ssid, password, network.channel,
                                  network.bssid.length() ? network.address : nullptr, network.bssid,
                                  network.auth);
}

// Validate the request and start a connection
bool WifiService::TryToConnect(const String& ssid, const String& password, int32_t channel,
                                         const uint8_t* bssid, const String& expectedBSSID,
                                         wifi_auth_mode_t auth, bool automatic) {
    if (radioOperation != RadioOperation::Idle || !ssid.length() || ssid.length() > 32 ||
        (auth != WIFI_AUTH_OPEN && (!SupportsPassword(auth) || !IsPasswordValid(password)))) {
        return false;
    }

    if (GetMode() == WIFI_OFF && !SetMode(WIFI_STA)) {
        SetConnectionState(ConnectionState::Failed);
        return false;
    }

    targetSSID = ssid;
    targetBSSID = expectedBSSID;

    pendingPassword = auth == WIFI_AUTH_OPEN ? String() : password;
    pendingAuthenticationMode = auth;
    isAutomaticConnectionAttempt = automatic;
    if (!automatic) {

        reconnectSSID = String();
    }

    WiFi.setAutoReconnect(false);

    WiFi.disconnect(false, false);
    WiFi.setMinSecurity(auth == WIFI_AUTH_OPEN ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA_PSK);

    radioOperation = RadioOperation::Connecting;

    connectionStartedAtMs = millis();

    SetConnectionState(ConnectionState::Connecting);
    ++wifiStateChangeCount;

    WiFi.begin(targetSSID.c_str(), pendingPassword.length() ? pendingPassword.c_str() : nullptr, channel,
               bssid);
    return true;
}

#pragma endregion Connection Setup

#pragma region Retry Scheduling

void WifiService::ResetReconnectDelay() {
    reconnectScheduledAtMs = millis();
    reconnectDelayMs = RETRY_MIN_MS;
}

// Increase the delay between failed reconnect attempts
void WifiService::IncreaseReconnectDelay() {
    reconnectScheduledAtMs = millis();
    reconnectDelayMs = std::min<uint32_t>(reconnectDelayMs * 2, RETRY_MAX_MS);
}

#pragma endregion Retry Scheduling

#pragma region Connection Completion

// Save successful manual connections and clear pending credentials
void WifiService::FinishConnectionAttempt(ConnectionState result) {

    radioOperation = RadioOperation::Idle;
    if (result == ConnectionState::Connected) {
        if (!isAutomaticConnectionAttempt) {

            if (credentialStore.SaveNetwork(targetSSID, pendingPassword, pendingAuthenticationMode)) {
                RefreshRememberedNetworks();
                reconnectSSID = targetSSID;
            }
        }
        ResetReconnectDelay();
    } else {

        WiFi.disconnect(false, false);
        if (isAutomaticConnectionAttempt) {
            IncreaseReconnectDelay();
        }
    }

    pendingPassword = String();
    isAutomaticConnectionAttempt = false;
    SetConnectionState(result);
}

#pragma endregion Connection Completion

#pragma region Connection Polling

// Poll for success, failure and timeout
void WifiService::CheckConnectionStatus() {
    const wl_status_t status = WiFi.status();
    if (status != lastDriverStatus) {
        lastDriverStatus = status;
        ++wifiStateChangeCount;
    }
    if (IsConnecting()) {

        const bool targetConnected = status == WL_CONNECTED && WiFi.SSID() == targetSSID &&
                                     (!targetBSSID.length() || WiFi.BSSIDstr() == targetBSSID);
        if (targetConnected) {
            FinishConnectionAttempt(ConnectionState::Connected);
        } else if (millis() - connectionStartedAtMs >= connectionTimeoutMs) {
            FinishConnectionAttempt(ConnectionState::TimedOut);
        } else if (millis() - connectionStartedAtMs >= 1000 &&
                   (status == WL_CONNECT_FAILED || status == WL_NO_SSID_AVAIL)) {
            FinishConnectionAttempt(ConnectionState::Failed);
        }
        return;
    }
    if (status == WL_CONNECTED) {
        SetConnectionState(ConnectionState::Connected);
    } else if (connectionState == ConnectionState::Connected) {
        SetConnectionState(ConnectionState::Disconnected);
        ResetReconnectDelay();
    }
}

#pragma endregion Connection Polling

#pragma region Automatic Reconnect

// Retry the saved network when the radio is idle
void WifiService::TryToReconnect() {
    if (!autoReconnectEnabled || !reconnectSSID.length() || IsConnected() ||
        radioOperation != RadioOperation::Idle || (GetMode() != WIFI_STA && GetMode() != WIFI_AP_STA) ||
        millis() - reconnectScheduledAtMs < reconnectDelayMs) {
        return;
    }

    const auto* record = credentialStore.FindSavedNetwork(reconnectSSID);
    if (!record) {
        reconnectSSID = String();
        return;
    }

    if (!TryToConnect(String(record->ssid), String(record->password), 0, nullptr, String(),
                                static_cast<wifi_auth_mode_t>(record->auth), true)) {
        IncreaseReconnectDelay();
    }
}

#pragma endregion Automatic Reconnect

#pragma region Disconnect

// Disconnect and disable retries for the selected network
bool WifiService::DisconnectFromNetwork() {
    if (IsScanning()) {
        return false;
    }

    reconnectSSID = String();
    const bool persisted = credentialStore.ClearLastConnectedNetwork();

    WiFi.setAutoReconnect(false);

    const bool disconnected = WiFi.disconnect(false, false);

    radioOperation = RadioOperation::Idle;
    isAutomaticConnectionAttempt = false;

    pendingPassword = String();
    targetSSID = String();
    targetBSSID = String();
    SetConnectionState(ConnectionState::Disconnected);
    ++wifiStateChangeCount;
    return persisted && (disconnected || !IsConnected());
}

#pragma endregion Disconnect

#pragma region State Transitions

void WifiService::SetConnectionState(ConnectionState state) {
    if (connectionState != state) {
        connectionState = state;

        ++wifiStateChangeCount;
    }
}

#pragma endregion State Transitions

#pragma endregion Connection
