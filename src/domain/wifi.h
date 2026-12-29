#pragma once

#include <Arduino.h>
#include <WiFi.h>

// Scanned or saved WiFi network data
struct WifiEntry {
    String ssid;
    int32_t rssi = 0;

    wifi_auth_mode_t auth = WIFI_AUTH_OPEN;
    int32_t channel = 0;

    String bssid;

    uint8_t address[6]{};
};

// Information about the active connection
struct WifiConnectionInfo {
    String ssid;

    String bssid;

    String mac;

    int32_t rssi = 0;
    int32_t channel = 0;

    IPAddress ip;
    IPAddress gateway;
    IPAddress subnet;
    IPAddress dns;
};

enum class ScanState { Idle, Running, Complete, Failed };

enum class WifiScanOwner { NetworkList, DiagnosticTools };

// Current operation using the WiFi radio
enum class RadioOperation { Idle, Scanning, Connecting };

enum class ConnectionState { Idle, Connecting, Connected, Failed, TimedOut, Disconnected };

// Snapshot of the WiFi service state
struct WifiDeviceState {
    ScanState scan = ScanState::Idle;
    RadioOperation radio = RadioOperation::Idle;
    ConnectionState connection = ConnectionState::Idle;

    wl_status_t status = WL_DISCONNECTED;
    bool connected = false;
    WifiConnectionInfo info{};
    uint32_t scanResultsChangeCount = 0;

    bool IsScanning() const { return radio == RadioOperation::Scanning; }
    bool IsConnecting() const { return radio == RadioOperation::Connecting; }
    bool IsConnected() const { return connected; }
};
