#pragma once

#include "constants.h"
#include "types.h"

#include <Arduino.h>
#include <WiFi.h>
#include <vector>
#include "services/WifiNetworkStore/WifiNetworkStore.h"

// Manages WiFi scans, connections and remembered networks
class WifiService {
public:

#pragma region Lifecycle

    WifiService() = default;
    WifiService(const WifiService&) = delete;
    WifiService& operator=(const WifiService&) = delete;

    enum { MAX_NETWORKS = NetworkConfig::MAX_WIFI_NETWORKS };

    bool Initialize();

    void UpdateWifiState();

#pragma endregion Lifecycle

#pragma region Scanning

    bool ScanNetworks();
    void CancelNetworkScan();

    bool ScanAccessPointsForDiagnostics();
    void CancelDiagnosticAccessPointScan();
    ScanState GetDiagnosticScanState() const { return diagnosticScanState; }
    uint32_t GetDiagnosticScanResultsChangeCount() const { return diagnosticScanResultsChangeCount; }
    int GetDiagnosticDiscoveredAccessPointCount() const { return diagnosticDiscoveredAccessPointCount; }

    const std::vector<WifiEntry>& GetDiagnosticAccessPoints() const { return diagnosticAccessPoints; }

#pragma endregion Scanning

#pragma region Connection Actions

    bool ConnectToNetwork(const String& ssid, const String& password = String());

    bool ConnectToNetwork(const WifiEntry& network, const String& password = String());

    bool DisconnectFromNetwork();

#pragma endregion Connection Actions

#pragma region Remembered Networks

    const std::vector<WifiEntry>& GetRememberedNetworks() const { return rememberedNetworks; }

    bool IsNetworkRemembered(const String& ssid) const;
    bool CanConnectToRememberedNetwork(const WifiEntry& network) const;
    bool ConnectToRememberedNetwork(const WifiEntry& network);
    bool ConnectToRememberedNetwork(const String& ssid);
    bool ForgetNetwork(const String& ssid);
    uint32_t GetRememberedNetworksChangeCount() const { return rememberedNetworksChangeCount; }

#pragma endregion Remembered Networks

#pragma region Connection Targets

    String GetTargetSSID() const { return targetSSID; }

    const String& GetTargetBSSID() const { return targetBSSID; }

    const String& GetReconnectSSID() const { return reconnectSSID; }
    bool IsAutoReconnecting() const { return isAutomaticConnectionAttempt && IsConnecting(); }
    bool HasReconnectTarget() const { return autoReconnectEnabled && reconnectSSID.length() != 0; }

#pragma endregion Connection Targets

#pragma region State Queries

    bool IsScanning() const;
    bool IsConnecting() const;

    bool IsConnected() const;

    ScanState GetScanState() const;
    RadioOperation GetRadioOperation() const;
    ConnectionState GetConnectionState() const;
    wl_status_t GetConnectionStatus() const;

#pragma endregion State Queries

#pragma region Scan Results

    const std::vector<WifiEntry>& GetScannedNetworks() const;

    int GetDiscoveredNetworkCount() const;
    uint32_t GetWifiStateChangeCount() const;
    uint32_t GetScanResultsChangeCount() const;

#pragma endregion Scan Results

#pragma region Connection Information

    String GetSSID() const;

    String GetBSSID() const;
    int32_t GetRSSI() const;
    IPAddress GetIPAddress() const;
    WifiConnectionInfo GetConnectionInfo() const;

    bool GetConnectedNetwork(WifiEntry& network) const;

#pragma endregion Connection Information

#pragma region Configuration Getters

    bool IsAutoReconnectEnabled() const;
    wifi_mode_t GetMode() const;
    uint32_t GetConnectionTimeout() const;

#pragma endregion Configuration Getters

#pragma region Configuration Setters

    void SetAutoReconnect(bool enabled);

    bool SetMode(wifi_mode_t mode);
    void SetConnectionTimeout(uint32_t timeoutMs);

#pragma endregion Configuration Setters

#pragma region Network Information Helpers

    static const char* GetAuthenticationName(wifi_auth_mode_t auth);

    static bool SupportsPassword(wifi_auth_mode_t auth);

    static bool IsPasswordValid(const String& password);
    static const char* GetFrequencyBandName(int32_t channel);

#pragma endregion Network Information Helpers

private:

#pragma region Radio State

    // Shared state for operations using the radio
    ScanState scanState = ScanState::Idle;

    RadioOperation radioOperation = RadioOperation::Idle;

    ConnectionState connectionState = ConnectionState::Idle;

    wl_status_t lastDriverStatus = WL_DISCONNECTED;

    uint32_t connectionTimeoutMs = NetworkConfig::WIFI_CONNECT_TIMEOUT_MS;
    uint32_t connectionStartedAtMs = 0;

    uint32_t wifiStateChangeCount = 0;
    uint32_t scanResultsChangeCount = 0;

#pragma endregion Radio State

#pragma region Scan Cache

    int discoveredNetworkCount = 0;

    std::vector<WifiEntry> scannedNetworks;

    WifiScanOwner scanOwner = WifiScanOwner::NetworkList;

    bool discardScanResults = false;
    ScanState diagnosticScanState = ScanState::Idle;

    uint32_t diagnosticScanResultsChangeCount = 0;

    int diagnosticDiscoveredAccessPointCount = 0;

    std::vector<WifiEntry> diagnosticAccessPoints;

    bool TryToStartNetworkScan(WifiScanOwner requestedScanOwner);
    void CancelOwnedScan(WifiScanOwner requestedScanOwner);

#pragma endregion Scan Cache

#pragma region Connection State

    String targetSSID;
    String targetBSSID;

    String pendingPassword;
    wifi_auth_mode_t pendingAuthenticationMode = WIFI_AUTH_OPEN;

#pragma endregion Connection State

#pragma region Remembered Storage

    WifiNetworkStore credentialStore;

    std::vector<WifiEntry> rememberedNetworks;
    void RefreshRememberedNetworks();
    uint32_t rememberedNetworksChangeCount = 0;

#pragma endregion Remembered Storage

#pragma region Reconnect Policy

    // Settings for automatic connection retries
    bool autoReconnectEnabled = true;
    bool isAutomaticConnectionAttempt = false;
    String reconnectSSID;

    uint32_t reconnectScheduledAtMs = 0;
    uint32_t reconnectDelayMs = NetworkConfig::WIFI_RETRY_MIN_MS;
    static constexpr uint32_t RETRY_MIN_MS = NetworkConfig::WIFI_RETRY_MIN_MS;
    static constexpr uint32_t RETRY_MAX_MS = NetworkConfig::WIFI_RETRY_MAX_MS;

#pragma endregion Reconnect Policy

#pragma region Connection and Scan Helpers

    void TryToReconnect();

    void FinishConnectionAttempt(ConnectionState result);
    void ResetReconnectDelay();
    void IncreaseReconnectDelay();

    void FinishNetworkScan(int16_t result);

    void CheckConnectionStatus();

    bool TryToConnect(const String& ssid, const String& password, int32_t channel,
                                const uint8_t* bssid, const String& expectedBSSID, wifi_auth_mode_t auth,
                                bool automatic = false);

    void SetConnectionState(ConnectionState state);

#pragma endregion Connection and Scan Helpers
};
