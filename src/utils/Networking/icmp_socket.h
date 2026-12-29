#pragma once

#include "utils/Networking/socket_utils.h"
#include "utils/Networking/icmp_packet.h"
#include "config/messages.h"
#include <errno.h>
#include <lwip/inet.h>

// Nonblocking ICMP socket helpers
namespace IcmpSocket {
    enum class ReceiveStatus { NoMatchingReply, ReplyReceived, ReceiveFailed };

    inline const char* OpenNonBlockingSocket(int& socketDescriptor) {
        socketDescriptor = lwip_socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
        if (socketDescriptor < 0) {
            return Messages::Common::MSG_RAW_ICMP_SOCKET_UNAVAILABLE;
        }
        if (!SocketUtils::SetNonBlocking(socketDescriptor)) {
            SocketUtils::Close(socketDescriptor);
            return Messages::Common::MSG_SOCKET_SETUP_FAILED;
        }
        return nullptr;
    }

    inline bool SetTimeToLive(int socketDescriptor, int hopLimit) {
        return lwip_setsockopt(socketDescriptor, IPPROTO_IP, IP_TTL, &hopLimit, sizeof(hopLimit)) >= 0;
    }

    inline bool SendPacket(int socketDescriptor, const sockaddr_in& destinationAddress,
                           const uint8_t* packetBytes, size_t packetLength) {
        return lwip_sendto(socketDescriptor, packetBytes, packetLength, 0,
                           reinterpret_cast<const sockaddr*>(&destinationAddress),
                           sizeof(destinationAddress)) == static_cast<int>(packetLength);
    }

    template <size_t ReceiveBufferSize, typename ReplyMatcher>
    ReceiveStatus ReceiveMatchingReply(int socketDescriptor, ReplyMatcher matchesReply) {
        uint8_t packetBytes[ReceiveBufferSize];
        for (int receiveAttemptIndex = 0; receiveAttemptIndex < 8; ++receiveAttemptIndex) {
            const int receivedPacketLength = lwip_recvfrom(socketDescriptor, packetBytes,
                sizeof(packetBytes), 0, nullptr, nullptr);
            if (receivedPacketLength < 0) {
                return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR
                    ? ReceiveStatus::NoMatchingReply : ReceiveStatus::ReceiveFailed;
            }
            if (matchesReply(packetBytes, static_cast<size_t>(receivedPacketLength))) {
                return ReceiveStatus::ReplyReceived;
            }
        }
        return ReceiveStatus::NoMatchingReply;
    }
}
