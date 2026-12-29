#pragma once

#include "types.h"
#include <Arduino.h>
#include <WiFiUdp.h>
#include <lwip/ip_addr.h>

// Performs asynchronous DNS queries
class DnsResolver {
public:
    using Status = DnsStatus;
    ~DnsResolver() {
        CloseQuerySocket();
    }
    bool ResolveHostname(const String& hostnameInput);
    bool CheckDnsResponse();
    void ClearDnsQuery();
    Status GetStatus() const { return status; }

    const String& GetMessage() const { return statusMessage; }
    IPAddress GetResolvedAddress() const { return resolvedAddress; }
    IPAddress GetDnsServer() const { return serverAddress; }

private:
    WiFiUDP dnsSocket;
    IPAddress serverAddress;
    IPAddress resolvedAddress;
    String queriedHostname;
    String statusMessage;
    Status status = Status::Idle;
    uint16_t transactionId = 0;

    uint32_t queryStartedAtMs = 0;
    uint8_t aliasQueryCount = 0;
    bool SendAddressQuery(const String& hostname);
    bool SetError(const char* errorMessage);
    void CloseQuerySocket();
};
