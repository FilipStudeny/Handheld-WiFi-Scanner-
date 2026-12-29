#pragma once

#include <Arduino.h>
#include "config/network.h"

#pragma region Activity

// Frame counts for one activity sample
struct WifiActivitySample {

    uint32_t managementFrameCount = 0;
    uint32_t controlFrameCount = 0;
    uint32_t dataFrameCount = 0;
    int32_t averageRssiDbm = 0;
    uint32_t sampleDurationMs = 0;

    uint32_t Total() const { return managementFrameCount + controlFrameCount + dataFrameCount; }
    uint32_t Rate() const {

        return sampleDurationMs ? static_cast<uint32_t>(uint64_t(Total()) * 1000 / sampleDurationMs) : 0;
    }
};

#pragma endregion Activity

#pragma region Channels

enum class WifiBand { GHz24, GHz5 };

struct WifiChannelSummary {
    int channelNumber = 0;
    int accessPointCount = 0;
    int32_t strongestRssiDbm = -127;
};

#pragma endregion Channels

#pragma region DNS

enum class DnsStatus { Idle, Resolving, Resolved, Error };

#pragma endregion DNS

#pragma region Events

enum class NetworkEventKind : uint8_t { Started, Stopped, Associated, Disconnected, GotIP, LostIP };

struct NetworkEventEntry {
    uint64_t seconds = 0;
    NetworkEventKind kind = NetworkEventKind::Started;
    char ssid[33]{};
    uint8_t bssid[6]{};

    uint16_t reason = 0;
    uint8_t channel = 0;
    uint32_t ipv4 = 0;
};

struct NetworkEventSnapshot {
    NetworkEventEntry eventEntries[NetworkConfig::EVENT_LOG_CAPACITY]{};
    uint32_t eventHistoryChangeCount = 0;
    uint32_t overwrittenEventCount = 0;
    int storedEventCount = 0;
};

#pragma endregion Events

#pragma region LAN Discovery

enum class LanDiscoveryStatus { Ready, Running, Finished, Stopped, Error };

// Discovered device information
struct LanHost {
    uint32_t ipv4Address = 0;
    uint32_t roundTripTimeMs = 0;
    uint8_t macAddress[6]{};
    bool isLocalDevice = false;
    bool isGateway = false;
    bool receivedEchoReply = false;
    bool hasMacAddress = false;
};

#pragma endregion LAN Discovery

#pragma region LAN Scan Plan

// Subnet discovery plan
namespace LanDiscoveryProtocol {
    struct Plan {
        uint32_t firstHostAddress = 0;
        uint32_t lastHostAddress = 0;
        uint32_t localIpv4Address = 0;
        int subnetPrefixLength = 0;
        int remoteHostAddressCount = 0;
        uint32_t At(int hostAddressIndex) const {
            const uint32_t candidateAddress = firstHostAddress + uint32_t(hostAddressIndex);
            return candidateAddress + (candidateAddress >= localIpv4Address ? 1u : 0u);
        }
    };
}

#pragma endregion LAN Scan Plan

#pragma region Ping

enum class PingStatus { Ready, Resolving, Pinging, Finished, Stopped, Error };

enum class PingReplyKind : uint8_t { Reply, Timeout };

struct PingReply {
    PingReplyKind kind;
    uint32_t sequence;
    uint32_t elapsedMs;
};

struct PingResults {
    uint32_t sentPacketCount = 0;
    uint32_t receivedReplyCount = 0;
    uint32_t minimumRoundTripTimeMs = 0;
    uint32_t maximumRoundTripTimeMs = 0;
    uint64_t totalRoundTripTimeMs = 0;

    uint32_t AverageMs() const { return receivedReplyCount ? totalRoundTripTimeMs / receivedReplyCount : 0; }
    uint32_t LossPercent() const { return sentPacketCount && receivedReplyCount <= sentPacketCount ? (sentPacketCount - receivedReplyCount) * 100 / sentPacketCount : 0; }
};

#pragma endregion Ping

#pragma region Signal

struct SignalSample {
    int16_t dbm;
    bool valid;
};

struct SignalStatistics {
    size_t validSampleCount = 0;
    int16_t minimumRssiDbm = 0;
    int16_t maximumRssiDbm = 0;
    int32_t totalRssiDbm = 0;

    int32_t AverageDbm() const { return validSampleCount ? totalRssiDbm / static_cast<int32_t>(validSampleCount) : 0; }
};

#pragma endregion Signal

#pragma region Subnet

namespace Ipv4Subnet {
    struct Range {
        uint32_t subnetMask;
        uint32_t networkAddress;
        uint32_t lastSubnetAddress;
        uint32_t firstUsableAddress;
        uint32_t lastUsableAddress;
        uint64_t usableAddressCount;
    };
}

#pragma endregion Subnet

#pragma region TCP

enum class TcpStatus { Idle, Resolving, Connecting, Connected, Refused, Timeout, Error };

#pragma endregion TCP

#pragma region Traceroute

enum class TracerouteStatus { Ready, Resolving, Running, Finished, Stopped, Error };

enum class TracerouteReply : uint8_t {
    EchoReply = 0,
    DestinationUnreachable = 3,
    TimeExceeded = 11,
    Timeout = 255
};

struct TracerouteResult {
    uint8_t hopNumber;
    uint8_t probeNumber;
    IPAddress routerAddress;
    uint32_t roundTripTimeMs;
    TracerouteReply replyType;
};

#pragma endregion Traceroute
