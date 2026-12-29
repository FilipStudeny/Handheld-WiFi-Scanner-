#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>

class WifiNetworkStore {
public:
    static constexpr int Capacity = 12;

    // Stored network credentials and security mode
    struct Record {

        char ssid[33];
        char password[65];

        uint8_t auth;
    };

    bool Initialize();

    const Record* FindSavedNetwork(const String& ssid) const;

    const Record* GetSavedNetworkAt(int savedNetworkSlotIndex) const;
    const Record* GetLastConnectedNetwork() const;

    bool SaveNetwork(const String& ssid, const String& password, wifi_auth_mode_t auth);
    bool RemoveSavedNetwork(const String& ssid);
    bool ClearLastConnectedNetwork();

private:
    // Persistent network records and reconnect information
    struct Data {

        uint32_t version;
        uint8_t lastConnectedSlotPlusOne;

        Record records[Capacity];
    };

    Preferences preferences;
    Data storedData{};

    bool storageReady = false;

    int FindNetworkSlot(const String& ssid) const;
    bool PersistUpdatedData(const Data& updatedData);
};
