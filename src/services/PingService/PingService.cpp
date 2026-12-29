#include "services/PingService/PingService.h"
#include "utils/Networking/network_target.h"
#include "utils/Networking/icmp_socket.h"
#include "utils/Networking/socket_utils.h"
#include <WiFi.h>
#include <esp_random.h>
#include <lwip/inet.h>
#include <cstring>

#pragma region Lifecycle

bool PingService::IsBusy() const {
    return pingStatus == PingStatus::Resolving || pingStatus == PingStatus::Pinging;
}

void PingService::ClosePingSession() {
    SocketUtils::Close(socketFd);
    dnsResolver.ClearDnsQuery();
    isAwaitingPingReply = false;
}

void PingService::CancelPingAndClearResults() {
    ClosePingSession();
    for (auto& reply : replyHistory) {
        reply = {};
    }
    pingResults = {};
    pingDestination = {};
    requestedPacketCount = NetworkConfig::DEFAULT_PING_COUNT;
    storedReplyCount = 0;
    icmpIdentifier = 0;
    packetSequence = 0;
    packetSentAtMs = 0;
    ++pingResultsChangeCount;
    resolvedAddress = String();
    statusMessage = Messages::Common::MSG_READY;
    pingStatus = PingStatus::Ready;
}

void PingService::ClearPingResults() {
    if (!IsBusy()) {
        CancelPingAndClearResults();
    }
}

void PingService::StopPinging() {
    if (!IsBusy()) {
        return;
    }
    ClosePingSession();
    pingStatus = PingStatus::Stopped;
    statusMessage = Messages::Common::MSG_STOPPED;
}

bool PingService::SetError(const String& errorMessage) {
    statusMessage = errorMessage;
    ClosePingSession();
    pingStatus = PingStatus::Error;
    return false;
}

#pragma endregion Lifecycle

#pragma region Connection

// Resolve the target and prepare the ping session
bool PingService::SendPingToAddress(const String& input, uint32_t packetCount) {
    if (IsBusy()) {
        return false;
    }
    CancelPingAndClearResults();
    if (WiFi.status() != WL_CONNECTED) {
        return SetError(Messages::Common::MSG_CONNECT_TO_WIFI_FIRST);
    }
    String targetHost = input;
    targetHost.trim();
    if (!targetHost.length() || targetHost.length() > 253) {
        return SetError(Messages::Ping::MSG_INVALID_TARGET);
    }
    if (!packetCount || packetCount > MAX_COUNT) {
        return SetError(Messages::Ping::MSG_INVALID_PACKET_COUNT);
    }
    requestedPacketCount = packetCount;
    if (targetHost.indexOf(':') >= 0) {
        return SetError(Messages::Ping::MSG_IPV4_ADDRESSES_ONLY);
    }
    IPAddress targetAddress;
    const auto resolutionStatus = NetworkTarget::ResolveIpv4Address(targetHost, dnsResolver, targetAddress);
    if (resolutionStatus == NetworkTarget::ResolutionStatus::AddressReady) {
        return OpenPingSocket(targetAddress);
    }
    if (resolutionStatus == NetworkTarget::ResolutionStatus::ResolutionFailed) {
        return SetError(dnsResolver.GetMessage());
    }
    pingStatus = PingStatus::Resolving;
    statusMessage = Messages::Common::MSG_RESOLVING_HOSTNAME;
    return true;
}

bool PingService::OpenPingSocket(const IPAddress& address) {
    dnsResolver.ClearDnsQuery();
    resolvedAddress = address.toString();
    pingDestination.sin_family = AF_INET;
    if (inet_pton(AF_INET, resolvedAddress.c_str(), &pingDestination.sin_addr) != 1) {
        return SetError(Messages::Ping::MSG_INVALID_IP);
    }
    if (const char* socketError = IcmpSocket::OpenNonBlockingSocket(socketFd)) {
        return SetError(socketError);
    }
    icmpIdentifier = static_cast<uint16_t>(esp_random());
    pingStatus = PingStatus::Pinging;
    statusMessage = Messages::Ping::MSG_PINGING;
    return true;
}

#pragma endregion Connection

#pragma region Packets

bool PingService::SendPingPacket() {
    uint8_t packet[40]{};
    IcmpPacket::WriteEchoRequest(packet, sizeof(packet), icmpIdentifier, ++packetSequence);
    packetSentAtMs = millis();
    if (!IcmpSocket::SendPacket(socketFd, pingDestination, packet, sizeof(packet))) {
        return SetError(Messages::Common::MSG_ICMP_SEND_FAILED);
    }
    ++pingResults.sentPacketCount;
    isAwaitingPingReply = true;
    return true;
}

// Accept only replies matching the current probe
bool PingService::IsMatchingPingReply(const uint8_t* packet, size_t length) const {
    size_t icmpMessageLength = 0;
    const uint8_t* icmpMessage = IcmpPacket::ReadValidatedMessage(packet, length, icmpMessageLength);
    return icmpMessage && memcmp(packet + 12, &pingDestination.sin_addr, 4) == 0 &&
           IcmpPacket::MatchesEchoReply(icmpMessage, icmpIdentifier, packetSequence);
}

// Record latency or packet loss
void PingService::RecordPingReply(bool hasReceivedReply) {
    const uint32_t elapsedMs = hasReceivedReply ? millis() - packetSentAtMs : 0;
    if (hasReceivedReply) {
        ++pingResults.receivedReplyCount;
        if (pingResults.receivedReplyCount == 1 || elapsedMs < pingResults.minimumRoundTripTimeMs) {
            pingResults.minimumRoundTripTimeMs = elapsedMs;
        }
        if (elapsedMs > pingResults.maximumRoundTripTimeMs) {
            pingResults.maximumRoundTripTimeMs = elapsedMs;
        }
        pingResults.totalRoundTripTimeMs += elapsedMs;
    }
    replyHistory[storedReplyCount++] = {hasReceivedReply ? PingReplyKind::Reply : PingReplyKind::Timeout,
                                 packetSequence, elapsedMs};
    ++pingResultsChangeCount;
    isAwaitingPingReply = false;
    if (pingResults.sentPacketCount >= requestedPacketCount) {
        ClosePingSession();
        pingStatus = PingStatus::Finished;
        statusMessage = Messages::Common::MSG_FINISHED;
    }
}

#pragma endregion Packets

#pragma region Update

// Poll for replies and schedule the next packet
bool PingService::ProcessPingReplies() {
    if (!IsBusy()) {
        return false;
    }
    if (WiFi.status() != WL_CONNECTED) {
        StopPinging();
        return true;
    }
    if (pingStatus == PingStatus::Resolving) {
        IPAddress targetAddress;
        const auto resolutionStatus = NetworkTarget::CheckAddressResolution(dnsResolver, targetAddress);
        if (resolutionStatus == NetworkTarget::ResolutionStatus::ResolvingHostname) {
            return false;
        }
        if (resolutionStatus == NetworkTarget::ResolutionStatus::AddressReady) {
            OpenPingSocket(targetAddress);
        } else {
            SetError(dnsResolver.GetMessage());
        }
        return true;
    }
    if (!isAwaitingPingReply) {
        if (!pingResults.sentPacketCount || millis() - packetSentAtMs >= NetworkConfig::PING_INTERVAL_MS) {
            SendPingPacket();
            return true;
        }
        return false;
    }
    const auto receiveStatus = IcmpSocket::ReceiveMatchingReply<512>(socketFd,
        [this](const uint8_t* packetBytes, size_t packetLength) {
            return IsMatchingPingReply(packetBytes, packetLength);
        });
    if (receiveStatus == IcmpSocket::ReceiveStatus::ReceiveFailed) {
        SetError(Messages::Common::MSG_ICMP_RECEIVE_FAILED);
        return true;
    }
    if (receiveStatus == IcmpSocket::ReceiveStatus::ReplyReceived) {
        RecordPingReply(true);
        return true;
    }
    if (millis() - packetSentAtMs >= NetworkConfig::PING_TIMEOUT_MS) {
        RecordPingReply(false);
        return true;
    }
    return false;
}

#pragma endregion Update
