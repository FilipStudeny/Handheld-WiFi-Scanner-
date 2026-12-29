#pragma once

#include "domain/networking.h"
#include <stdint.h>

#pragma region Helpers

// Parse addresses and calculate IPv4 ranges
namespace Ipv4Subnet {
    inline bool ParseAddress(const char*& addressCursor, uint32_t& address) {
        if (!addressCursor) { return false; }
        address = 0;
        for (int octetIndex = 0; octetIndex < 4; ++octetIndex) {
            unsigned octetValue = 0;
            unsigned octetDigitCount = 0;
            while (*addressCursor >= '0' && *addressCursor <= '9') {
                octetValue = octetValue * 10 + unsigned(*addressCursor++ - '0');
                if (++octetDigitCount > 3 || octetValue > 255) { return false; }
            }
            if (!octetDigitCount) { return false; }
            address = (address << 8) | octetValue;
            if (octetIndex < 3) {
                if (*addressCursor != '.') { return false; }
                ++addressCursor;
            }
        }
        return *addressCursor == '\0' || *addressCursor == '/';
    }
    inline bool ParseCidr(const char* addressCursor, uint32_t& address, int& prefixLength) {
        if (!ParseAddress(addressCursor, address) || *addressCursor != '/') { return false; }
        ++addressCursor;
        if (!*addressCursor) { return false; }
        prefixLength = 0;
        while (*addressCursor) {
            char prefixDigit = *addressCursor++;
            if (prefixDigit < '0' || prefixDigit > '9') { return false; }
            prefixLength = prefixLength * 10 + prefixDigit - '0';
            if (prefixLength > 32) { return false; }
        }
        return true;
    }
    inline uint32_t Mask(int prefixLength) { return prefixLength ? (0xffffffffu << (32 - prefixLength)) : 0u; }
    inline int PrefixFromMask(uint32_t subnetMask) {
        int prefixLength = 0;
        while (prefixLength < 32 && (subnetMask & (0x80000000u >> prefixLength))) {
            ++prefixLength;
        }
        return subnetMask == Mask(prefixLength) ? prefixLength : -1;
    }

    // Calculate the network, broadcast and host range
    inline Range Calculate(uint32_t address, int prefixLength) {
        const uint32_t subnetMask = Mask(prefixLength);
        const uint32_t networkAddress = address & subnetMask;
        const uint32_t lastSubnetAddress = networkAddress | ~subnetMask;
        const uint32_t reservedAddressCount = prefixLength < 31 ? 1u : 0u;
        return {subnetMask,
                networkAddress,
                lastSubnetAddress,
                networkAddress + reservedAddressCount,
                lastSubnetAddress - reservedAddressCount,
                (uint64_t(1) << (32 - prefixLength)) - 2 * reservedAddressCount};
    }
}

#pragma endregion Helpers
