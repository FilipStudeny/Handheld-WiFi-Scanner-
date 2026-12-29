#include "services/WifiNetworkStore/WifiNetworkStore.h"
#include <cstring>

#pragma region Storage Configuration

namespace {
    constexpr uint32_t STORAGE_VERSION = 1;
    constexpr char STORAGE_KEY[] = "networks";
}

#pragma endregion Storage Configuration

#pragma region Initialization

// Load the saved network records from storage
bool WifiNetworkStore::Initialize() {
    if (storageReady) {
        return true;
    }
    storedData = {};
    storedData.version = STORAGE_VERSION;
    storageReady = preferences.begin("wifi-memory", false);
    if (!storageReady) {
        return false;
    }

    if (!preferences.isKey(STORAGE_KEY)) {
        return true;
    }

    Data loadedData{};
    if (preferences.getBytesLength(STORAGE_KEY) != sizeof(loadedData) ||
        preferences.getBytes(STORAGE_KEY, &loadedData, sizeof(loadedData)) != sizeof(loadedData) ||
        loadedData.version != STORAGE_VERSION || loadedData.lastConnectedSlotPlusOne > Capacity) {
        preferences.end();
        storageReady = false;
        return false;
    }

    for (auto& credentialRecord : loadedData.records) {
        credentialRecord.ssid[32] = '\0';
        credentialRecord.password[64] = '\0';
    }
    storedData = loadedData;
    return true;
}

#pragma endregion Initialization

#pragma region Lookup

int WifiNetworkStore::FindNetworkSlot(const String& ssid) const {
    if (!ssid.length()) {
        return -1;
    }
    for (int credentialSlotIndex = 0; credentialSlotIndex < Capacity; ++credentialSlotIndex) {
        if (ssid == storedData.records[credentialSlotIndex].ssid) {
            return credentialSlotIndex;
        }
    }
    return -1;
}

const WifiNetworkStore::Record* WifiNetworkStore::GetSavedNetworkAt(int savedNetworkSlotIndex) const {
    if (savedNetworkSlotIndex < 0 || savedNetworkSlotIndex >= Capacity || !storedData.records[savedNetworkSlotIndex].ssid[0]) {
        return nullptr;
    }
    return &storedData.records[savedNetworkSlotIndex];
}

const WifiNetworkStore::Record* WifiNetworkStore::FindSavedNetwork(const String& ssid) const {
    return GetSavedNetworkAt(FindNetworkSlot(ssid));
}

const WifiNetworkStore::Record* WifiNetworkStore::GetLastConnectedNetwork() const {
    return storedData.lastConnectedSlotPlusOne ? GetSavedNetworkAt(storedData.lastConnectedSlotPlusOne - 1) : nullptr;
}

#pragma endregion Lookup

#pragma region Persistence

// Save updated records before replacing the local copy
bool WifiNetworkStore::PersistUpdatedData(const Data& updatedData) {
    if (!storageReady) {
        return false;
    }
    if (std::memcmp(&storedData, &updatedData, sizeof(storedData)) == 0) {
        return true;
    }

    if (preferences.putBytes(STORAGE_KEY, &updatedData, sizeof(updatedData)) != sizeof(updatedData)) {
        return false;
    }
    storedData = updatedData;
    return true;
}

#pragma endregion Persistence

#pragma region Record Actions

// Add or update a saved WiFi network
bool WifiNetworkStore::SaveNetwork(const String& ssid, const String& password, wifi_auth_mode_t auth) {
    if (!ssid.length() || ssid.length() > 32 || password.length() > 64) {
        return false;
    }
    int savedNetworkSlotIndex = FindNetworkSlot(ssid);
    if (savedNetworkSlotIndex < 0) {
        for (int credentialSlotIndex = 0; credentialSlotIndex < Capacity; ++credentialSlotIndex) {
            if (!GetSavedNetworkAt(credentialSlotIndex)) {
                savedNetworkSlotIndex = credentialSlotIndex;
                break;
            }
        }
    }
    if (savedNetworkSlotIndex < 0) {
        return false;
    }

    Data updatedData = storedData;
    auto& credentialRecord = updatedData.records[savedNetworkSlotIndex];
    credentialRecord = {};
    ssid.toCharArray(credentialRecord.ssid, sizeof(credentialRecord.ssid));
    password.toCharArray(credentialRecord.password, sizeof(credentialRecord.password));
    credentialRecord.auth = static_cast<uint8_t>(auth);
    updatedData.lastConnectedSlotPlusOne = savedNetworkSlotIndex + 1;
    return PersistUpdatedData(updatedData);
}

bool WifiNetworkStore::RemoveSavedNetwork(const String& ssid) {
    const int savedNetworkSlotIndex = FindNetworkSlot(ssid);
    if (savedNetworkSlotIndex < 0) {
        return false;
    }
    Data updatedData = storedData;
    updatedData.records[savedNetworkSlotIndex] = {};
    if (updatedData.lastConnectedSlotPlusOne == savedNetworkSlotIndex + 1) {
        updatedData.lastConnectedSlotPlusOne = 0;
    }
    return PersistUpdatedData(updatedData);
}

bool WifiNetworkStore::ClearLastConnectedNetwork() {
    if (!storedData.lastConnectedSlotPlusOne) {
        return true;
    }
    Data updatedData = storedData;
    updatedData.lastConnectedSlotPlusOne = 0;
    return PersistUpdatedData(updatedData);
}

#pragma endregion Record Actions
