#include "services/WifiService/WifiService.h"

#include "utils/Networking/wifi_scan_results.h"
#include <algorithm>
#include <utility>
#include <cstring>
#include <esp_wifi.h>

#pragma region Helpers

namespace {

    bool ReadScanEntry(uint8_t driverScanResultIndex, WifiEntry& scannedNetwork) {

        const uint8_t* address = WiFi.BSSID(driverScanResultIndex);
        if (!address) {
            return false;
        }
        scannedNetwork.ssid = WiFi.SSID(driverScanResultIndex);
        scannedNetwork.rssi = WiFi.RSSI(driverScanResultIndex);

        scannedNetwork.auth = WiFi.encryptionType(driverScanResultIndex);
        scannedNetwork.channel = WiFi.channel(driverScanResultIndex);
        scannedNetwork.bssid = WiFi.BSSIDstr(driverScanResultIndex);

        std::memcpy(scannedNetwork.address, address, sizeof(scannedNetwork.address));
        return true;
    }
    // Copy and sort scan results for the requesting page
    void CopyScanResults(int driverScanResult, bool isDiagnosticScan, std::vector<WifiEntry>& networks) {
        networks.clear();
        const int readableNetworkCount = std::min<int>(driverScanResult, NetworkConfig::MAX_READABLE_SCAN_RESULTS);
        const size_t maximumNetworkCount = isDiagnosticScan ? readableNetworkCount : WifiService::MAX_NETWORKS;
        networks.reserve(maximumNetworkCount);

        for (int scanResultIndex = 0; scanResultIndex < readableNetworkCount; ++scanResultIndex) {
            WifiEntry scannedNetwork;
            if (!ReadScanEntry(static_cast<uint8_t>(scanResultIndex), scannedNetwork)) {
                continue;
            }
            if (isDiagnosticScan && (scannedNetwork.channel <= 0 || scannedNetwork.rssi >= 0)) {
                continue;
            }
            if (networks.size() < maximumNetworkCount) {
                networks.push_back(std::move(scannedNetwork));
            } else {
                auto weakestNetwork = std::min_element(networks.begin(), networks.end(),
                    [](const WifiEntry& firstNetwork, const WifiEntry& secondNetwork) {
                        return WifiScanResults::HasStrongerSignal(secondNetwork, firstNetwork);
                    });
                if (scannedNetwork.rssi > weakestNetwork->rssi) {
                    *weakestNetwork = std::move(scannedNetwork);
                }
            }
        }
        if (isDiagnosticScan) {
            std::sort(networks.begin(), networks.end(),
                [](const WifiEntry& firstNetwork, const WifiEntry& secondNetwork) {
                    return firstNetwork.channel == secondNetwork.channel
                        ? WifiScanResults::HasStrongerSignal(firstNetwork, secondNetwork)
                        : firstNetwork.channel < secondNetwork.channel;
                });
        } else {
            WifiScanResults::SortBySignalStrength(networks);
        }
    }

}

#pragma endregion Helpers
#pragma region Scanning

#pragma region Scan Requests

bool WifiService::ScanNetworks() {
    return TryToStartNetworkScan(WifiScanOwner::NetworkList);
}

bool WifiService::ScanAccessPointsForDiagnostics() {
    return TryToStartNetworkScan(WifiScanOwner::DiagnosticTools);
}

// Reserve the radio and start an asynchronous scan
bool WifiService::TryToStartNetworkScan(WifiScanOwner requestedScanOwner) {
    if (radioOperation != RadioOperation::Idle) {
        return false;
    }

    scanOwner = requestedScanOwner;
    const bool isDiagnosticScan = requestedScanOwner == WifiScanOwner::DiagnosticTools;
    discardScanResults = false;
    if (GetMode() == WIFI_OFF && !SetMode(WIFI_STA)) {
        FinishNetworkScan(WIFI_SCAN_FAILED);
        return false;
    }

    radioOperation = RadioOperation::Scanning;
    if (isDiagnosticScan) {
        diagnosticAccessPoints.clear();
        diagnosticDiscoveredAccessPointCount = 0;
        diagnosticScanState = ScanState::Running;

        ++diagnosticScanResultsChangeCount;
    } else {
        scannedNetworks.clear();
        discoveredNetworkCount = 0;
        scanState = ScanState::Running;
        ++scanResultsChangeCount;
    }
    ++wifiStateChangeCount;

    const int16_t driverScanResult = WiFi.scanNetworks(true, isDiagnosticScan);

    if (driverScanResult == WIFI_SCAN_RUNNING) {
        return true;
    }

    FinishNetworkScan(driverScanResult);

    return driverScanResult >= 0;
}

#pragma endregion Scan Requests

#pragma region Scan Results

// Save the results and release driver scan memory
void WifiService::FinishNetworkScan(int16_t driverScanResult) {
    const bool isDiagnosticScan = scanOwner == WifiScanOwner::DiagnosticTools;
    auto& networks = isDiagnosticScan ? diagnosticAccessPoints : scannedNetworks;
    auto& driverDiscoveredNetworkCount = isDiagnosticScan ? diagnosticDiscoveredAccessPointCount : discoveredNetworkCount;
    auto& currentScanState = isDiagnosticScan ? diagnosticScanState : scanState;
    auto& scanResultsChangeCounter = isDiagnosticScan ? diagnosticScanResultsChangeCount : scanResultsChangeCount;

    if (!discardScanResults) {
        driverDiscoveredNetworkCount = driverScanResult >= 0 ? driverScanResult : 0;
        if (driverScanResult >= 0) {
            CopyScanResults(driverScanResult, isDiagnosticScan, networks);
            currentScanState = ScanState::Complete;
        } else {
            networks.clear();
            currentScanState = ScanState::Failed;
        }
        ++scanResultsChangeCounter;
    }
    if (driverScanResult < 0) {
        esp_wifi_scan_stop();
    }
    WiFi.scanDelete();
    scanOwner = WifiScanOwner::NetworkList;
    discardScanResults = false;
    radioOperation = RadioOperation::Idle;
    ++wifiStateChangeCount;
}

#pragma endregion Scan Results

#pragma region Scan Cancellation

void WifiService::CancelNetworkScan() {
    std::vector<WifiEntry>().swap(scannedNetworks);
    discoveredNetworkCount = 0;
    scanState = ScanState::Idle;
    ++scanResultsChangeCount;
    ++wifiStateChangeCount;
    CancelOwnedScan(WifiScanOwner::NetworkList);
}

void WifiService::CancelDiagnosticAccessPointScan() {
    std::vector<WifiEntry>().swap(diagnosticAccessPoints);
    diagnosticDiscoveredAccessPointCount = 0;
    diagnosticScanState = ScanState::Idle;
    ++diagnosticScanResultsChangeCount;
    ++wifiStateChangeCount;
    CancelOwnedScan(WifiScanOwner::DiagnosticTools);
}

// Only cancel a scan owned by the requesting page
void WifiService::CancelOwnedScan(WifiScanOwner requestedScanOwner) {
    if (scanOwner != requestedScanOwner || !IsScanning() || discardScanResults) {
        return;
    }
    discardScanResults = true;

    esp_wifi_scan_stop();
}

#pragma endregion Scan Cancellation

#pragma endregion Scanning
