#include "services/LanDiscoveryService/LanDiscoveryService.h"
#include "utils/Networking/icmp_socket.h"
#include "utils/Networking/socket_utils.h"
#include "utils/Networking/network_format.h"
#include "constants.h"
#include <WiFi.h>
#include <esp_netif.h>
#include <esp_random.h>
#include <lwip/sockets.h>
#include <lwip/inet.h>
#include <lwip/etharp.h>
#include <lwip/netif.h>
#include <cstring>

#pragma region Internal Helpers

namespace {
    struct ArpLookup {
        int interfaceIndex;
        uint32_t localIpv4Address;
        uint32_t subnetMask;
        uint32_t currentProbeAddress;
        uint8_t cachedMacAddress[6];
        bool hasCachedMacAddress;
    };

    esp_err_t ReadArp(void* context) {
#if LWIP_ARP
        auto& arpLookup = *static_cast<ArpLookup*>(context);
        auto* interface = netif_get_by_index(uint8_t(arpLookup.interfaceIndex));
        if (!interface || !netif_is_up(interface) || !netif_is_link_up(interface) ||
            netif_ip4_addr(interface)->addr != htonl(arpLookup.localIpv4Address) ||
            netif_ip4_netmask(interface)->addr != htonl(arpLookup.subnetMask)) {
            return ESP_ERR_INVALID_STATE;
        }
        ip4_addr_t ip{};

        ip.addr = htonl(arpLookup.currentProbeAddress);
        struct eth_addr* cachedMacAddress = nullptr;
        const ip4_addr_t* resolved = nullptr;
        if (etharp_find_addr(interface, &ip, &cachedMacAddress, &resolved) >= 0 && cachedMacAddress) {
            memcpy(arpLookup.cachedMacAddress, cachedMacAddress->addr, sizeof(arpLookup.cachedMacAddress));
            arpLookup.hasCachedMacAddress = true;
        }
#else
        (void)context;
#endif
        return ESP_OK;
    }
}

#pragma endregion Internal Helpers

#pragma region Address Formatting

String LanDiscoveryService::FormatMac(const Host& discoveredHost) {
    if (!discoveredHost.hasMacAddress) {
        return Messages::Common::MSG_UNAVAILABLE;
    }
    return NetworkFormat::MacAddress(discoveredHost.macAddress);
}

#pragma endregion Address Formatting

#pragma region Lifecycle

void LanDiscoveryService::CloseDiscoverySocket() {
    SocketUtils::Close(socketFd);
    isAwaitingProbeReply = false;
}
void LanDiscoveryService::ClearDiscoveredHosts() {
    CloseDiscoverySocket();
    for (auto& discoveredHost : discoveredHosts) {
        discoveredHost = {};
    }
    scanPlan = {};
    status = Status::Ready;
    discoveryStatusMessage = Messages::Common::MSG_READY;
    scannedNetworkSSID = String();
    checkedRemoteAddressCount = 0;
    discoveredHostCount = 0;
    interfaceIndex = 0;
    subnetMask = 0;
    gatewayAddress = 0;
    currentProbeAddress = 0;
    probeSentAtMs = 0;
    lastNetworkCheckAtMs = 0;
    probeSessionNonce = 0;
    icmpIdentifier = 0;
    probeSequenceNumber = 0;
    hasSentDiscoveryProbe = false;
}
bool LanDiscoveryService::ReportDiscoveryError(const char* errorMessage) {
    CloseDiscoverySocket();
    status = Status::Error;
    discoveryStatusMessage = errorMessage;
    return false;
}
void LanDiscoveryService::StopNetworkDiscovery() {
    if (!IsBusy()) {
        return;
    }
    CloseDiscoverySocket();
    status = Status::Stopped;
    discoveryStatusMessage = Messages::Lan::MSG_STOPPED_PARTIAL_RESULTS;
}

#pragma endregion Lifecycle

#pragma region Network Validation

bool LanDiscoveryService::IsStillOnSameNetwork() const {
    return WiFi.status() == WL_CONNECTED && NetworkFormat::ToIpv4Number(WiFi.localIP()) == scanPlan.localIpv4Address &&
           NetworkFormat::ToIpv4Number(WiFi.subnetMask()) == subnetMask && NetworkFormat::ToIpv4Number(WiFi.gatewayIP()) == gatewayAddress &&
           WiFi.SSID() == scannedNetworkSSID;
}

#pragma endregion Network Validation

#pragma region Discovery Setup

// Prepare a scan using the connected network subnet
bool LanDiscoveryService::ScanLocalNetwork() {
    if (IsBusy()) {
        return false;
    }
    ClearDiscoveredHosts();
    if (WiFi.status() != WL_CONNECTED) {
        return ReportDiscoveryError(Messages::Common::MSG_CONNECT_TO_WIFI_FIRST);
    }
    const uint32_t localIpv4Address = NetworkFormat::ToIpv4Number(WiFi.localIP());
    subnetMask = NetworkFormat::ToIpv4Number(WiFi.subnetMask());
    gatewayAddress = NetworkFormat::ToIpv4Number(WiFi.gatewayIP());
    scannedNetworkSSID = WiFi.SSID();
    if (!LanDiscoveryProtocol::MakePlan(localIpv4Address, subnetMask, scanPlan)) {
        return ReportDiscoveryError(Messages::Lan::MSG_REQUIRES_VALID_24_32_IPV4_SUBNET);
    }
    auto* stationInterface = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    if (!stationInterface) {
        return ReportDiscoveryError(Messages::Lan::MSG_WIFI_INTERFACE_UNAVAILABLE);
    }
    interfaceIndex = esp_netif_get_netif_impl_index(stationInterface);
    if (interfaceIndex <= 0 || interfaceIndex > 255) {
        return ReportDiscoveryError(Messages::Lan::MSG_WIFI_INTERFACE_UNAVAILABLE);
    }
    if (!IsStillOnSameNetwork()) {
        return ReportDiscoveryError(Messages::Lan::MSG_WIFI_NETWORK_CHANGED);
    }
    Host localDevice{};
    localDevice.ipv4Address = localIpv4Address;
    localDevice.isLocalDevice = true;
    localDevice.isGateway = localIpv4Address == gatewayAddress;
    localDevice.hasMacAddress = esp_netif_get_mac(stationInterface, localDevice.macAddress) == ESP_OK;
    discoveredHosts[discoveredHostCount] = localDevice;
    ++discoveredHostCount;
    if (!scanPlan.remoteHostAddressCount) {
        status = Status::Finished;
        discoveryStatusMessage = Messages::Lan::MSG_NO_OTHER_HOSTS_IN_SUBNET;
        return true;
    }
    if (const char* socketError = IcmpSocket::OpenNonBlockingSocket(socketFd)) {
        return ReportDiscoveryError(socketError);
    }
    sockaddr_in source{};
    source.sin_family = AF_INET;

    source.sin_addr.s_addr = htonl(localIpv4Address);
    if (lwip_bind(socketFd, reinterpret_cast<const sockaddr*>(&source), sizeof(source)) < 0) {
        return ReportDiscoveryError(Messages::Lan::MSG_CANNOT_BIND_WIFI_ADDRESS);
    }
    if (!IcmpSocket::SetTimeToLive(socketFd, 1)) {
        return ReportDiscoveryError(Messages::Common::MSG_CANNOT_SET_IP_TTL);
    }
    probeSessionNonce = esp_random();
    icmpIdentifier = uint16_t(esp_random());
    lastNetworkCheckAtMs = millis();
    status = Status::Running;
    discoveryStatusMessage = Messages::Common::MSG_SCANNING_IN_PROGRESS;
    return true;
}

#pragma endregion Discovery Setup

#pragma region Probe Processing

// Send an ICMP probe to the next host
bool LanDiscoveryService::SendHostDiscoveryProbe() {
    currentProbeAddress = scanPlan.At(checkedRemoteAddressCount);
    probeSequenceNumber = uint16_t(checkedRemoteAddressCount + 1);
    uint8_t icmpPacket[LanDiscoveryProtocol::ECHO_SIZE];

    LanDiscoveryProtocol::BuildEcho(icmpPacket, icmpIdentifier, probeSequenceNumber, probeSessionNonce);
    sockaddr_in destination{};
    destination.sin_family = AF_INET;

    destination.sin_addr.s_addr = htonl(currentProbeAddress);
    probeSentAtMs = millis();
    hasSentDiscoveryProbe = true;
    if (!IcmpSocket::SendPacket(socketFd, destination, icmpPacket, sizeof(icmpPacket))) {
        return ReportDiscoveryError(Messages::Lan::MSG_ICMP_SEND_FAILED_PARTIAL_RESULTS);
    }
    isAwaitingProbeReply = true;
    return true;
}
// Record the discovered host and advance the scan
void LanDiscoveryService::FinishHostDiscoveryProbe(bool receivedEchoReply, uint32_t roundTripTimeMs) {
    Host discoveredHost{};
    discoveredHost.ipv4Address = currentProbeAddress;
    discoveredHost.isGateway = currentProbeAddress == gatewayAddress;
    discoveredHost.receivedEchoReply = receivedEchoReply;
    discoveredHost.roundTripTimeMs = roundTripTimeMs;

    ArpLookup arpLookup{interfaceIndex, scanPlan.localIpv4Address, subnetMask, currentProbeAddress, {}, false};
    if (esp_netif_tcpip_exec(ReadArp, &arpLookup) == ESP_OK && arpLookup.hasCachedMacAddress) {
        discoveredHost.hasMacAddress = true;
        memcpy(discoveredHost.macAddress, arpLookup.cachedMacAddress, sizeof(discoveredHost.macAddress));
    }
    if (discoveredHost.receivedEchoReply || discoveredHost.hasMacAddress) {
        discoveredHosts[discoveredHostCount] = discoveredHost;
        ++discoveredHostCount;
    }
    ++checkedRemoteAddressCount;
    isAwaitingProbeReply = false;
    if (checkedRemoteAddressCount >= scanPlan.remoteHostAddressCount) {
        CloseDiscoverySocket();
        status = Status::Finished;
        discoveryStatusMessage = Messages::Common::MSG_FINISHED;
    }
}

#pragma endregion Probe Processing

#pragma region Update

// Process replies and timeouts without blocking
bool LanDiscoveryService::CheckDiscoveryProgress() {
    if (!IsBusy()) {
        return false;
    }
    const uint32_t currentTimeMs = millis();
    if (WiFi.status() != WL_CONNECTED) {
        ReportDiscoveryError(Messages::Common::MSG_WIFI_DISCONNECTED);
        return true;
    }
    if (currentTimeMs - lastNetworkCheckAtMs >= 250) {
        lastNetworkCheckAtMs = currentTimeMs;
        if (!IsStillOnSameNetwork()) {
            ReportDiscoveryError(Messages::Lan::MSG_WIFI_NETWORK_CHANGED);
            return true;
        }
    }
    if (!isAwaitingProbeReply) {

        if (hasSentDiscoveryProbe && currentTimeMs - probeSentAtMs < MIN_PROBE_INTERVAL_MS) {
            return false;
        }
        if (!IsStillOnSameNetwork()) {
            ReportDiscoveryError(Messages::Lan::MSG_WIFI_NETWORK_CHANGED);
            return true;
        }
        return !SendHostDiscoveryProbe();
    }
    const auto receiveStatus = IcmpSocket::ReceiveMatchingReply<128>(socketFd,
        [this](const uint8_t* packetBytes, size_t packetLength) {
            return LanDiscoveryProtocol::IsEchoReply(packetBytes, packetLength,
                currentProbeAddress, scanPlan.localIpv4Address, icmpIdentifier,
                probeSequenceNumber, probeSessionNonce);
        });
    if (receiveStatus == IcmpSocket::ReceiveStatus::ReceiveFailed) {
        ReportDiscoveryError(Messages::Common::MSG_ICMP_RECEIVE_FAILED);
        return true;
    }
    if (receiveStatus == IcmpSocket::ReceiveStatus::ReplyReceived) {
        FinishHostDiscoveryProbe(true, millis() - probeSentAtMs);
        return true;
    }
    if (millis() - probeSentAtMs >= PROBE_TIMEOUT_MS) {
        FinishHostDiscoveryProbe(false, 0);
        return true;
    }
    return false;
}

#pragma endregion Update
