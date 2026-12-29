#pragma once

#include "utils/Networking/network_bytes.h"

// Read and write ICMP packet data
namespace IcmpPacket {
    inline size_t GetIpv4HeaderLength(const uint8_t* packet, size_t length) {
        if (length < 20 || (packet[0] >> 4) != 4) {
            return 0;
        }
        const size_t headerLength = (packet[0] & 15) * 4;
        return headerLength >= 20 && headerLength <= length && packet[9] == 1 ? headerLength : 0;
    }

    // Validate the packet before reading ICMP fields
    inline const uint8_t* ReadValidatedMessage(const uint8_t* packetBytes, size_t receivedPacketLength,
                                               size_t& icmpMessageLength) {
        icmpMessageLength = 0;
        const size_t ipv4HeaderLength = GetIpv4HeaderLength(packetBytes, receivedPacketLength);
        if (!ipv4HeaderLength) {
            return nullptr;
        }
        const size_t ipv4PacketLength = NetworkBytes::ReadUint16(packetBytes + 2);
        if (ipv4PacketLength < ipv4HeaderLength + 8 || ipv4PacketLength > receivedPacketLength) {
            return nullptr;
        }
        const uint8_t* icmpMessage = packetBytes + ipv4HeaderLength;
        icmpMessageLength = ipv4PacketLength - ipv4HeaderLength;
        return NetworkBytes::InternetChecksum(icmpMessage, icmpMessageLength) == 0 ? icmpMessage : nullptr;
    }

    inline bool MatchesEchoReply(const uint8_t* icmpMessage, uint16_t expectedIdentifier,
                                 uint16_t expectedSequenceNumber) {
        return icmpMessage[0] == 0 && icmpMessage[1] == 0 &&
               NetworkBytes::ReadUint16(icmpMessage + 4) == expectedIdentifier &&
               NetworkBytes::ReadUint16(icmpMessage + 6) == expectedSequenceNumber;
    }

    inline void WriteEchoRequest(uint8_t* packet, size_t length, uint16_t identifier, uint16_t sequence) {
        packet[0] = 8;
        NetworkBytes::WriteUint16(packet + 4, identifier);
        NetworkBytes::WriteUint16(packet + 6, sequence);
        NetworkBytes::WriteUint16(packet + 2, NetworkBytes::InternetChecksum(packet, length));
    }
}
