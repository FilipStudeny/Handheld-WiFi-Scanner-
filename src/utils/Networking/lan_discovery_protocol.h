#pragma once

#include "domain/networking.h"
#include <stdint.h>
#include <stddef.h>
#include "utils/Networking/ipv4_subnet.h"
#include "utils/Networking/icmp_packet.h"

#pragma region Helpers

namespace LanDiscoveryProtocol {
    constexpr int MAX_HOSTS = 254;
    constexpr size_t ECHO_SIZE = 16;

    // Limit discovery to a supported subnet range
    inline bool MakePlan(uint32_t localIpv4Address, uint32_t subnetMask, Plan& scanPlan) {
        scanPlan = {};
        const int prefixLength = Ipv4Subnet::PrefixFromMask(subnetMask);
        if (prefixLength < 24 || !localIpv4Address || (localIpv4Address >> 24) == 127 || (localIpv4Address >> 24) >= 224) { return false; }
        const auto range = Ipv4Subnet::Calculate(localIpv4Address, prefixLength);
        if (localIpv4Address < range.firstUsableAddress || localIpv4Address > range.lastUsableAddress) { return false; }
        scanPlan.firstHostAddress = range.firstUsableAddress;
        scanPlan.lastHostAddress = range.lastUsableAddress;
        scanPlan.localIpv4Address = localIpv4Address;
        scanPlan.subnetPrefixLength = prefixLength;
        scanPlan.remoteHostAddressCount = int(range.usableAddressCount) - 1;
        return true;
    }

    inline void BuildEcho(uint8_t (&packet)[ECHO_SIZE], uint16_t icmpIdentifier, uint16_t probeSequenceNumber, uint32_t probeSessionNonce) {
        for (auto& byte : packet) {
            byte = 0;
        }
        NetworkBytes::WriteUint16(packet + 8, uint16_t(probeSessionNonce >> 16));
        NetworkBytes::WriteUint16(packet + 10, uint16_t(probeSessionNonce));
        IcmpPacket::WriteEchoRequest(packet, ECHO_SIZE, icmpIdentifier, probeSequenceNumber);
    }

    inline uint32_t ReadAddress(const uint8_t* addressBytes) { return (uint32_t(addressBytes[0]) << 24) | (uint32_t(addressBytes[1]) << 16) | (uint32_t(addressBytes[2]) << 8) | addressBytes[3]; }

    // Match the reply to its host and probe session
    inline bool IsEchoReply(const uint8_t* packetBytes, size_t packetLength, uint32_t expectedSourceAddress, uint32_t localIpv4Address, uint16_t icmpIdentifier,
                            uint16_t probeSequenceNumber, uint32_t probeSessionNonce) {
        size_t icmpMessageLength = 0;
        const uint8_t* icmp = IcmpPacket::ReadValidatedMessage(packetBytes, packetLength, icmpMessageLength);
        if (!icmp || icmpMessageLength != ECHO_SIZE) { return false; }
        if (NetworkBytes::ReadUint16(packetBytes + 6) & 0x3fffu) {
            return false;
        }
        if (ReadAddress(packetBytes + 12) != expectedSourceAddress || ReadAddress(packetBytes + 16) != localIpv4Address) { return false; }
        return IcmpPacket::MatchesEchoReply(icmp, icmpIdentifier, probeSequenceNumber) &&
               ReadAddress(icmp + 8) == probeSessionNonce;
    }
}

#pragma endregion Helpers
