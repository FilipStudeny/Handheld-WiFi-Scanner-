#include "services/DnsResolver/DnsResolver.h"
#include "constants.h"
#include <WiFi.h>
#include <esp_random.h>
#include <cstring>
#include "utils/Networking/network_bytes.h"

#pragma region DNS Protocol Helpers

namespace {

    bool DecodeDnsName(const uint8_t* packetBytes, size_t packetLength, size_t& readOffset, String& hostname) {
        size_t decodeOffset = readOffset;
        bool followedCompressionPointer = false;
        hostname = "";
        for (int compressionHop = 0; compressionHop < 128; ++compressionHop) {
            if (decodeOffset >= packetLength) {
                return false;
            }
            const uint8_t labelLength = packetBytes[decodeOffset++];
            if (!labelLength) {
                if (!followedCompressionPointer) {
                    readOffset = decodeOffset;
                }
                return true;
            }

            if ((labelLength & 0xC0) == 0xC0) {
                if (decodeOffset >= packetLength) {
                    return false;
                }
                const size_t pointerOffset = ((labelLength & 63) << 8) | packetBytes[decodeOffset++];
                if (pointerOffset >= packetLength) {
                    return false;
                }
                if (!followedCompressionPointer) {
                    readOffset = decodeOffset;
                }
                followedCompressionPointer = true;
                decodeOffset = pointerOffset;
                continue;
            }
            if (labelLength > 63 || decodeOffset + labelLength > packetLength ||
                hostname.length() + labelLength + 1 > 254) {
                return false;
            }
            if (hostname.length()) {
                hostname += '.';
            }
            for (size_t characterIndex = 0; characterIndex < labelLength; ++characterIndex) {
                const char hostnameCharacter = char(packetBytes[decodeOffset++]);
                if (!((hostnameCharacter >= 'a' && hostnameCharacter <= 'z') || (hostnameCharacter >= 'A' && hostnameCharacter <= 'Z') || (hostnameCharacter >= '0' && hostnameCharacter <= '9') ||
                      hostnameCharacter == '-')) {
                    return false;
                }
                hostname += hostnameCharacter;
            }
        }
        return false;
    }
}

#pragma endregion DNS Protocol Helpers

#pragma region Lifecycle

bool DnsResolver::ResolveHostname(const String& hostnameInput) {
    ClearDnsQuery();
    if (WiFi.status() != WL_CONNECTED) {
        return SetError(Messages::Common::MSG_CONNECT_TO_WIFI_FIRST);
    }
    String hostname = hostnameInput;
    hostname.trim();
    if (hostname.endsWith(".")) {
        hostname.remove(hostname.length() - 1);
    }
    return SendAddressQuery(hostname);
}

void DnsResolver::ClearDnsQuery() {
    CloseQuerySocket();
    aliasQueryCount = 0;
    serverAddress = IPAddress(0, 0, 0, 0);
    resolvedAddress = IPAddress(0, 0, 0, 0);
    statusMessage = String();
    status = Status::Idle;
}

bool DnsResolver::SetError(const char* errorMessage) {
    CloseQuerySocket();
    status = Status::Error;
    statusMessage = errorMessage;
    return false;
}

#pragma endregion Lifecycle

#pragma region Query Construction

// Build and send a DNS address query
bool DnsResolver::SendAddressQuery(const String& hostname) {
    CloseQuerySocket();
    if (!hostname.length() || hostname.length() > 253) {
        return SetError(Messages::Dns::MSG_INVALID_HOSTNAME);
    }
    uint8_t packet[512]{};
    transactionId = uint16_t(esp_random());

    NetworkBytes::WriteUint16(packet, 0, transactionId);
    NetworkBytes::WriteUint16(packet, 2, 0x0100);
    NetworkBytes::WriteUint16(packet, 4, 1);
    size_t writeOffset = 12;
    size_t labelStartOffset = 0;
    for (size_t characterIndex = 0; characterIndex <= hostname.length(); ++characterIndex) {
        if (characterIndex < hostname.length() && hostname[characterIndex] != '.') {
            const char hostnameCharacter = hostname[characterIndex];
            if (!((hostnameCharacter >= 'a' && hostnameCharacter <= 'z') || (hostnameCharacter >= 'A' && hostnameCharacter <= 'Z') || (hostnameCharacter >= '0' && hostnameCharacter <= '9') || hostnameCharacter == '-')) {
                return SetError(Messages::Common::MSG_ENTER_IP_OR_HOSTNAME);
            }
            continue;
        }
        const size_t labelLength = characterIndex - labelStartOffset;
        if (!labelLength || labelLength > 63 || writeOffset + labelLength + 6 > sizeof(packet)) {
            return SetError(Messages::Dns::MSG_INVALID_HOSTNAME);
        }
        packet[writeOffset++] = uint8_t(labelLength);
        memcpy(packet + writeOffset, hostname.c_str() + labelStartOffset, labelLength);
        writeOffset += labelLength;
        labelStartOffset = characterIndex + 1;
    }

    packet[writeOffset++] = 0;
    NetworkBytes::WriteUint16(packet, writeOffset, 1);
    writeOffset += 2;
    NetworkBytes::WriteUint16(packet, writeOffset, 1);
    writeOffset += 2;
    serverAddress = WiFi.dnsIP(0);
    if (serverAddress == IPAddress(0, 0, 0, 0)) {
        serverAddress = WiFi.dnsIP(1);
    }
    if (serverAddress == IPAddress(0, 0, 0, 0)) {
        return SetError(Messages::Dns::MSG_NO_DNS_SERVER_CONFIGURED);
    }
    if (!dnsSocket.begin(uint16_t(49152 + esp_random() % 16384)) ||
        !dnsSocket.beginPacket(serverAddress, 53) || dnsSocket.write(packet, writeOffset) != writeOffset ||
        !dnsSocket.endPacket()) {
        return SetError(Messages::Dns::MSG_DNS_SEND_FAILED);
    }
    queriedHostname = hostname;
    queryStartedAtMs = millis();
    status = Status::Resolving;
    statusMessage = Messages::Common::MSG_RESOLVING_HOSTNAME;
    return true;
}

#pragma endregion Query Construction

#pragma region Socket Cleanup

void DnsResolver::CloseQuerySocket() {
    dnsSocket.stop();
    queriedHostname = String();
    transactionId = 0;
    queryStartedAtMs = 0;
}

#pragma endregion Socket Cleanup

#pragma region Response Processing

// Check and parse the DNS response
bool DnsResolver::CheckDnsResponse() {
    if (status != Status::Resolving) {
        return false;
    }
    if (WiFi.status() != WL_CONNECTED) {
        SetError(Messages::Common::MSG_WIFI_DISCONNECTED);
        return true;
    }

    if (millis() - queryStartedAtMs >= NetworkConfig::DNS_TIMEOUT_MS) {
        SetError(Messages::Dns::MSG_DNS_LOOKUP_TIMED_OUT);
        return true;
    }
    const int datagramSize = dnsSocket.parsePacket();
    if (datagramSize <= 0) {
        return false;
    }
    const bool matchesDnsServer = dnsSocket.remoteIP() == serverAddress && dnsSocket.remotePort() == 53;
    uint8_t packetBytes[512];
    const int bytesRead = dnsSocket.read(packetBytes, sizeof(packetBytes));
    while (dnsSocket.available()) {
        dnsSocket.read();
    }
    if (!matchesDnsServer || bytesRead < 12 || NetworkBytes::ReadUint16(packetBytes, 0) != transactionId) {
        return false;
    }

    const uint16_t dnsResponseFlags = NetworkBytes::ReadUint16(packetBytes, 2);

    if (!(dnsResponseFlags & 0x8000) || (dnsResponseFlags & 0x7800) || NetworkBytes::ReadUint16(packetBytes, 4) != 1) {
        return false;
    }
    if (datagramSize > int(sizeof(packetBytes)) || (dnsResponseFlags & 0x0200)) {
        SetError(Messages::Dns::MSG_DNS_REPLY_TRUNCATED);
        return true;
    }
    const size_t packetLength = bytesRead;
    size_t readOffset = 12;
    String questionHostname;
    if (!DecodeDnsName(packetBytes, packetLength, readOffset, questionHostname) || readOffset + 4 > packetLength ||
        !questionHostname.equalsIgnoreCase(queriedHostname) ||

        NetworkBytes::ReadUint16(packetBytes, readOffset) != 1 ||
        NetworkBytes::ReadUint16(packetBytes, readOffset + 2) != 1) {
        return false;
    }
    readOffset += 4;
    if (dnsResponseFlags & 15) {
        SetError(Messages::Dns::MSG_DNS_LOOKUP_FAILED);
        return true;
    }
    const size_t answerSectionOffset = readOffset;
    const uint16_t answerCount = NetworkBytes::ReadUint16(packetBytes, 6);
    String requestedAnswerName = queriedHostname;
    for (int aliasHopIndex = 0; aliasHopIndex < 8; ++aliasHopIndex) {
        readOffset = answerSectionOffset;
        String canonicalName;
        for (uint16_t answerRecordIndex = 0; answerRecordIndex < answerCount; ++answerRecordIndex) {
            String recordOwner;
            if (!DecodeDnsName(packetBytes, packetLength, readOffset, recordOwner) ||
                readOffset + 10 > packetLength) {
                SetError(Messages::Dns::MSG_INVALID_DNS_REPLY);
                return true;
            }
            const uint16_t recordType = NetworkBytes::ReadUint16(packetBytes, readOffset);
            const uint16_t recordClass = NetworkBytes::ReadUint16(packetBytes, readOffset + 2);
            const uint16_t recordDataLength = NetworkBytes::ReadUint16(packetBytes, readOffset + 8);
            readOffset += 10;
            if (readOffset + recordDataLength > packetLength) {
                SetError(Messages::Dns::MSG_INVALID_DNS_REPLY);
                return true;
            }
            if (recordClass == 1 && recordOwner.equalsIgnoreCase(requestedAnswerName)) {
                if (recordType == 1 && recordDataLength == 4) {
                    ip_addr_t ip{};
                    IPAddress resolvedIpv4Address(packetBytes[readOffset], packetBytes[readOffset + 1],
                                     packetBytes[readOffset + 2], packetBytes[readOffset + 3]);
                    const String resolvedAddressText = resolvedIpv4Address.toString();
                    CloseQuerySocket();
                    if (ipaddr_aton(resolvedAddressText.c_str(), &ip)) {
                        resolvedAddress = resolvedIpv4Address;
                        status = Status::Resolved;
                        statusMessage = Messages::Dns::MSG_RESOLVED;
                    } else {
                        SetError(Messages::Common::MSG_INVALID_DNS_ADDRESS);
                    }
                    return true;
                }
                if (recordType == 5) {
                    size_t aliasEndOffset = readOffset;
                    if (!DecodeDnsName(packetBytes, packetLength, aliasEndOffset, canonicalName) ||
                        aliasEndOffset != readOffset + recordDataLength) {
                        SetError(Messages::Dns::MSG_INVALID_DNS_ALIAS);
                        return true;
                    }
                }
            }
            readOffset += recordDataLength;
        }
        if (!canonicalName.length()) {
            if (!requestedAnswerName.equalsIgnoreCase(queriedHostname) && aliasQueryCount < 8) {
                ++aliasQueryCount;
                SendAddressQuery(requestedAnswerName);
            } else {
                SetError(Messages::Dns::MSG_NO_IPV4_DNS_ANSWER);
            }
            return true;
        }
        if (canonicalName.equalsIgnoreCase(requestedAnswerName)) {
            break;
        }
        requestedAnswerName = canonicalName;
    }
    SetError(Messages::Dns::MSG_DNS_ALIAS_LOOP_OR_LIMIT);
    return true;
}

#pragma endregion Response Processing
