#pragma once

#include "services/DnsResolver/DnsResolver.h"
#include "utils/Networking/ipv4_subnet.h"

namespace NetworkTarget {
    enum class ResolutionStatus { AddressReady, ResolvingHostname, ResolutionFailed };

    // Use a direct IPv4 address or start DNS resolution
    inline ResolutionStatus ResolveIpv4Address(const String& targetInput, DnsResolver& dnsResolver,
                                               IPAddress& resolvedAddress) {
        String targetHostname = targetInput;
        targetHostname.trim();
        const char* addressCursor = targetHostname.c_str();
        uint32_t numericAddress = 0;
        if (Ipv4Subnet::ParseAddress(addressCursor, numericAddress) && !*addressCursor) {
            resolvedAddress = IPAddress(uint8_t(numericAddress >> 24), uint8_t(numericAddress >> 16),
                                        uint8_t(numericAddress >> 8), uint8_t(numericAddress));
            return ResolutionStatus::AddressReady;
        }
        return dnsResolver.ResolveHostname(targetHostname)
            ? ResolutionStatus::ResolvingHostname : ResolutionStatus::ResolutionFailed;
    }

    inline ResolutionStatus CheckAddressResolution(DnsResolver& dnsResolver, IPAddress& resolvedAddress) {
        dnsResolver.CheckDnsResponse();
        if (dnsResolver.GetStatus() == DnsResolver::Status::Resolved) {
            resolvedAddress = dnsResolver.GetResolvedAddress();
            return ResolutionStatus::AddressReady;
        }
        if (dnsResolver.GetStatus() == DnsResolver::Status::Error) {
            return ResolutionStatus::ResolutionFailed;
        }
        return ResolutionStatus::ResolvingHostname;
    }
}
