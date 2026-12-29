#pragma once

#include "constants.h"
#include "types.h"

#include <Arduino.h>
#include <lwip/sockets.h>
#include "services/DnsResolver/DnsResolver.h"

// Manages ICMP ping requests and results
class PingService {
public:

#pragma region Lifecycle

    PingService() = default;
    ~PingService() {
        dnsResolver.ClearDnsQuery();
        ClosePingSession();
    }

    PingService(const PingService&) = delete;
    PingService& operator=(const PingService&) = delete;

#pragma endregion Lifecycle

#pragma region Actions and Update

    bool SendPingToAddress(const String& targetHost, uint32_t requestedPacketCount = NetworkConfig::DEFAULT_PING_COUNT);
    void StopPinging();
    void CancelPingAndClearResults();
    bool ProcessPingReplies();
    bool IsBusy() const;

#pragma endregion Actions and Update

#pragma region Results and Status

    PingStatus GetStatus() const { return pingStatus; }
    const String& GetMessage() const { return statusMessage; }
    const String& GetAddress() const { return resolvedAddress; }
    const PingResults& GetResults() const { return pingResults; }

    int GetReplyCount() const { return storedReplyCount; }

    uint32_t GetPingResultsChangeCount() const { return pingResultsChangeCount; }
    const PingReply& GetReply(int replyIndex) const { return replyHistory[replyIndex]; }
    void ClearPingResults();

#pragma endregion Results and Status

private:
    static constexpr uint32_t MAX_COUNT = NetworkConfig::MAX_PING_COUNT;
    int socketFd = -1;
    sockaddr_in pingDestination{};
    PingStatus pingStatus = PingStatus::Ready;
    DnsResolver dnsResolver;
    String resolvedAddress;
    String statusMessage = Messages::Common::MSG_READY;
    PingReply replyHistory[MAX_COUNT]{};
    int storedReplyCount = 0;
    uint32_t pingResultsChangeCount = 0;
    PingResults pingResults{};
    uint32_t requestedPacketCount = NetworkConfig::DEFAULT_PING_COUNT;
    uint16_t icmpIdentifier = 0;
    uint16_t packetSequence = 0;
    uint32_t packetSentAtMs = 0;
    bool isAwaitingPingReply = false;

    bool OpenPingSocket(const IPAddress& address);
    bool SendPingPacket();
    bool IsMatchingPingReply(const uint8_t* packet, size_t length) const;
    void RecordPingReply(bool hasReceivedReply);
    bool SetError(const String& errorMessage);
    void ClosePingSession();
};
