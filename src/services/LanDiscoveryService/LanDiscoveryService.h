#pragma once

#include "constants.h"
#include "types.h"
#include <Arduino.h>
#include "utils/Networking/lan_discovery_protocol.h"

// Manages local network discovery
class LanDiscoveryService {
public:
    using Status = LanDiscoveryStatus;
    using Host = LanHost;
    LanDiscoveryService() = default;
    ~LanDiscoveryService() {
        CloseDiscoverySocket();
    }
    LanDiscoveryService(const LanDiscoveryService&) = delete;
    LanDiscoveryService& operator=(const LanDiscoveryService&) = delete;
    bool ScanLocalNetwork();
    bool CheckDiscoveryProgress();
    void StopNetworkDiscovery();
    void ClearDiscoveredHosts();
    bool IsBusy() const { return status == Status::Running; }
    Status GetStatus() const { return status; }
    const String& GetStatusMessage() const { return discoveryStatusMessage; }
    const LanDiscoveryProtocol::Plan& GetScanPlan() const { return scanPlan; }
    int GetCheckedRemoteAddressCount() const { return checkedRemoteAddressCount; }
    int GetDiscoveredHostCount() const { return discoveredHostCount; }
    const Host& GetDiscoveredHost(int discoveredHostIndex) const { return discoveredHosts[discoveredHostIndex]; }
    static String FormatMac(const Host& discoveredHost);

private:
    static constexpr uint32_t PROBE_TIMEOUT_MS = NetworkConfig::LAN_PROBE_TIMEOUT_MS;
    static constexpr uint32_t MIN_PROBE_INTERVAL_MS = NetworkConfig::LAN_MIN_PROBE_INTERVAL_MS;
    Host discoveredHosts[LanDiscoveryProtocol::MAX_HOSTS]{};
    LanDiscoveryProtocol::Plan scanPlan{};
    Status status = Status::Ready;
    String discoveryStatusMessage = Messages::Common::MSG_READY;
    String scannedNetworkSSID;

    int socketFd = -1;
    int interfaceIndex = 0;
    int checkedRemoteAddressCount = 0;
    int discoveredHostCount = 0;
    uint32_t subnetMask = 0;
    uint32_t gatewayAddress = 0;
    uint32_t currentProbeAddress = 0;
    uint32_t probeSentAtMs = 0;
    uint32_t lastNetworkCheckAtMs = 0;
    uint32_t probeSessionNonce = 0;
    uint16_t icmpIdentifier = 0;
    uint16_t probeSequenceNumber = 0;
    bool isAwaitingProbeReply = false;
    bool hasSentDiscoveryProbe = false;
    void CloseDiscoverySocket();
    bool ReportDiscoveryError(const char* errorMessage);
    bool SendHostDiscoveryProbe();
    void FinishHostDiscoveryProbe(bool receivedEchoReply, uint32_t roundTripTimeMs);
    bool IsStillOnSameNetwork() const;
};
