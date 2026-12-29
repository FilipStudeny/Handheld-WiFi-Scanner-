#include "services/WifiService/WifiService.h"

#include <algorithm>
#include <utility>
#include <cstring>
#include <cctype>
#include <esp_wifi.h>

#pragma region Remembered Cache

// Rebuild the list from stored network records
void WifiService::RefreshRememberedNetworks() {
    rememberedNetworks.clear();
    for (int savedNetworkSlotIndex = 0; savedNetworkSlotIndex < WifiNetworkStore::Capacity; ++savedNetworkSlotIndex) {
        const auto* savedNetworkRecord = credentialStore.GetSavedNetworkAt(savedNetworkSlotIndex);
        if (!savedNetworkRecord) {
            continue;
        }
        WifiEntry rememberedNetwork;
        rememberedNetwork.ssid = savedNetworkRecord->ssid;
        rememberedNetwork.auth = static_cast<wifi_auth_mode_t>(savedNetworkRecord->auth);
        rememberedNetworks.push_back(rememberedNetwork);
    }
    ++rememberedNetworksChangeCount;
    ++wifiStateChangeCount;
}

#pragma endregion Remembered Cache

#pragma region Credential Lookup

bool WifiService::IsNetworkRemembered(const String& ssid) const {
    return credentialStore.FindSavedNetwork(ssid) != nullptr;
}

bool WifiService::CanConnectToRememberedNetwork(const WifiEntry& network) const {
    const auto* savedNetworkRecord = credentialStore.FindSavedNetwork(network.ssid);
    if (!savedNetworkRecord) {
        return false;
    }
    const auto auth = static_cast<wifi_auth_mode_t>(savedNetworkRecord->auth);
    return (auth == WIFI_AUTH_OPEN && network.auth == WIFI_AUTH_OPEN) ||
           (SupportsPassword(auth) && SupportsPassword(network.auth));
}

#pragma endregion Credential Lookup

#pragma region Connect and Forget

bool WifiService::ConnectToRememberedNetwork(const WifiEntry& network) {
    const auto* savedNetworkRecord = credentialStore.FindSavedNetwork(network.ssid);
    if (!savedNetworkRecord || !CanConnectToRememberedNetwork(network)) {
        return false;
    }
    return ConnectToNetwork(network, String(savedNetworkRecord->password));
}

bool WifiService::ConnectToRememberedNetwork(const String& ssid) {
    const auto* savedNetworkRecord = credentialStore.FindSavedNetwork(ssid);
    if (!savedNetworkRecord) {
        return false;
    }
    return TryToConnect(ssid, String(savedNetworkRecord->password), 0, nullptr, String(),
                                  static_cast<wifi_auth_mode_t>(savedNetworkRecord->auth));
}

// Remove the saved network and clear its reconnect target
bool WifiService::ForgetNetwork(const String& ssid) {
    const String forgottenSSID = ssid;
    if (radioOperation != RadioOperation::Idle || !credentialStore.RemoveSavedNetwork(forgottenSSID)) {
        return false;
    }
    RefreshRememberedNetworks();
    if (reconnectSSID == forgottenSSID) {
        reconnectSSID = String();
    }
    if (IsConnected() && GetSSID() == forgottenSSID) {
        return DisconnectFromNetwork();
    }
    return true;
}

#pragma endregion Connect and Forget
