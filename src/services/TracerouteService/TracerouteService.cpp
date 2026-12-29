#include "services/TracerouteService/TracerouteService.h"
#include "utils/Networking/network_target.h"
#include "utils/Networking/icmp_socket.h"
#include "utils/Networking/socket_utils.h"
#include "constants.h"
#include <WiFi.h>
#include <esp_random.h>
#include <lwip/inet.h>
#include <cstring>

#pragma region Lifecycle

void TracerouteService::CloseSockets() {
    dnsResolver.ClearDnsQuery();
    SocketUtils::Close(socketFd);
    isAwaitingProbeReply = false;
}
void TracerouteService::ClearTracerouteResults() {
    CloseSockets();
    for (auto& probeResult : tracerouteResults) {
        probeResult = {};
    }
    storedProbeResultCount = 0;
    currentHopNumber = 1;
    currentProbeNumber = 1;
    probeSequence = 0;
    icmpIdentifier = 0;
    probeSentAtMs = 0;
    destination = {};
    destinationReached = false;
    destinationUnreachable = false;
    status = Status::Ready;
    statusMessage = Messages::Common::MSG_READY;
    destinationAddress = String();
    ++tracerouteResultsChangeCount;
}
bool TracerouteService::SetError(const char* reason) {
    statusMessage = reason;
    CloseSockets();
    status = Status::Error;
    return false;
}
void TracerouteService::StopTraceroute() {
    if (!IsBusy()) {
        return;
    }
    CloseSockets();
    status = Status::Stopped;
    statusMessage = Messages::Common::MSG_STOPPED;
}

#pragma endregion Lifecycle

#pragma region Setup

bool TracerouteService::TraceRouteToAddress(const String& input) {
    if (IsBusy()) {
        return false;
    }
    ClearTracerouteResults();
    if (WiFi.status() != WL_CONNECTED) {
        return SetError(Messages::Common::MSG_CONNECT_TO_WIFI_FIRST);
    }
    IPAddress targetAddress;
    const auto resolutionStatus = NetworkTarget::ResolveIpv4Address(input, dnsResolver, targetAddress);
    if (resolutionStatus == NetworkTarget::ResolutionStatus::AddressReady) {
        return OpenIcmpSocket(targetAddress);
    }
    if (resolutionStatus == NetworkTarget::ResolutionStatus::ResolutionFailed) {
        return SetError(dnsResolver.GetMessage().c_str());
    }
    status = Status::Resolving;
    statusMessage = Messages::Common::MSG_RESOLVING;
    return true;
}
bool TracerouteService::OpenIcmpSocket(const IPAddress& ip) {
    dnsResolver.ClearDnsQuery();
    destinationAddress = ip.toString();
    destination.sin_family = AF_INET;
    if (inet_pton(AF_INET, destinationAddress.c_str(), &destination.sin_addr) != 1) {
        return SetError(Messages::Common::MSG_INVALID_IPV4_ADDRESS);
    }
    if (const char* socketError = IcmpSocket::OpenNonBlockingSocket(socketFd)) {
        return SetError(socketError);
    }
    icmpIdentifier = uint16_t(esp_random());
    status = Status::Running;
    statusMessage = Messages::Traceroute::MSG_TRACING;
    return true;
}

#pragma endregion Setup

#pragma region Probe Processing

// Send a probe with the current hop limit
bool TracerouteService::SendTracerouteProbe() {
    if (!IcmpSocket::SetTimeToLive(socketFd, currentHopNumber)) {
        return SetError(Messages::Common::MSG_CANNOT_SET_IP_TTL);
    }
    uint8_t packet[16]{};
    IcmpPacket::WriteEchoRequest(packet, sizeof(packet), icmpIdentifier, ++probeSequence);
    probeSentAtMs = millis();
    if (!IcmpSocket::SendPacket(socketFd, destination, packet, sizeof(packet))) {
        return SetError(Messages::Common::MSG_ICMP_SEND_FAILED);
    }
    isAwaitingProbeReply = true;
    return true;
}

#pragma endregion Probe Processing

#pragma region Reply Parsing

// Check whether the ICMP response matches the probe
bool TracerouteService::ParseIcmpResponse(const uint8_t* data, size_t packetLength, Result& probeResult) const {
    size_t icmpMessageLength = 0;
    const uint8_t* icmp = IcmpPacket::ReadValidatedMessage(data, packetLength, icmpMessageLength);
    if (!icmp) {
        return false;
    }
    const auto type = static_cast<TracerouteReply>(icmp[0]);
    if (type == TracerouteReply::EchoReply) {
        if (memcmp(data + 12, &destination.sin_addr, 4) != 0 ||
            !IcmpPacket::MatchesEchoReply(icmp, icmpIdentifier, probeSequence)) {
            return false;
        }
    } else if (type == TracerouteReply::TimeExceeded || type == TracerouteReply::DestinationUnreachable) {
        if (type == TracerouteReply::TimeExceeded && icmp[1] != 0) {
            return false;
        }
        const uint8_t* inner = icmp + 8;
        const size_t innerPacketLength = icmpMessageLength - 8;
        const size_t innerHeaderLength = IcmpPacket::GetIpv4HeaderLength(inner, innerPacketLength);
        if (!innerHeaderLength || innerPacketLength < innerHeaderLength + 8 ||
            memcmp(inner + 16, &destination.sin_addr, 4) != 0) {
            return false;
        }
        const uint8_t* originalRequest = inner + innerHeaderLength;
        if (originalRequest[0] != 8 || NetworkBytes::ReadUint16(originalRequest + 4) != icmpIdentifier ||

            NetworkBytes::ReadUint16(originalRequest + 6) != probeSequence) {
            return false;
        }
    } else {
        return false;
    }
    probeResult = {currentHopNumber, currentProbeNumber, IPAddress(data[12], data[13], data[14], data[15]), millis() - probeSentAtMs, type};
    return true;
}

#pragma endregion Reply Parsing

#pragma region Results

// Store the result and advance to the next probe
void TracerouteService::RecordProbeResult(Result probeResult) {
    if (storedProbeResultCount < MAX_RESULTS) {
        tracerouteResults[storedProbeResultCount++] = probeResult;
    }
    ++tracerouteResultsChangeCount;
    isAwaitingProbeReply = false;
    destinationReached |= probeResult.replyType == TracerouteReply::EchoReply;
    destinationUnreachable |= probeResult.replyType == TracerouteReply::DestinationUnreachable;
    if (currentProbeNumber < PROBES) {
        ++currentProbeNumber;
        return;
    }
    if (destinationReached || destinationUnreachable || currentHopNumber >= MAX_HOPS) {
        CloseSockets();
        status = Status::Finished;
        statusMessage = destinationReached       ? Messages::Traceroute::MSG_DESTINATION_REACHED
                        : destinationUnreachable ? Messages::Traceroute::MSG_DESTINATION_UNREACHABLE
                                                 : Messages::Traceroute::MSG_HOP_LIMIT_REACHED;
        return;
    }
    ++currentHopNumber;
    currentProbeNumber = 1;
}

#pragma endregion Results

#pragma region Update

// Poll for replies until each probe completes
bool TracerouteService::ProcessTracerouteReplies() {
    if (!IsBusy()) {
        return false;
    }
    if (WiFi.status() != WL_CONNECTED) {
        SetError(Messages::Common::MSG_WIFI_DISCONNECTED);
        return true;
    }
    if (status == Status::Resolving) {
        IPAddress targetAddress;
        const auto resolutionStatus = NetworkTarget::CheckAddressResolution(dnsResolver, targetAddress);
        if (resolutionStatus == NetworkTarget::ResolutionStatus::ResolvingHostname) {
            return false;
        }
        if (resolutionStatus == NetworkTarget::ResolutionStatus::AddressReady) {
            OpenIcmpSocket(targetAddress);
        } else {
            SetError(dnsResolver.GetMessage().c_str());
        }
        return true;
    }
    if (!isAwaitingProbeReply) {
        return !SendTracerouteProbe();
    }
    Result probeResult{};
    const auto receiveStatus = IcmpSocket::ReceiveMatchingReply<512>(socketFd,
        [this, &probeResult](const uint8_t* packetBytes, size_t packetLength) {
            return ParseIcmpResponse(packetBytes, packetLength, probeResult);
        });
    if (receiveStatus == IcmpSocket::ReceiveStatus::ReceiveFailed) {
        SetError(Messages::Common::MSG_ICMP_RECEIVE_FAILED);
        return true;
    }
    if (receiveStatus == IcmpSocket::ReceiveStatus::ReplyReceived) {
        RecordProbeResult(probeResult);
        return true;
    }
    if (millis() - probeSentAtMs >= NetworkConfig::TRACEROUTE_TIMEOUT_MS) {
        RecordProbeResult({currentHopNumber, currentProbeNumber, IPAddress(0, 0, 0, 0), 0, TracerouteReply::Timeout});
        return true;
    }
    return false;
}

#pragma endregion Update
