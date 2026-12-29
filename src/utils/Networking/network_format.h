#pragma once

#include <Arduino.h>
#include <IPAddress.h>
#include "constants.h"

#pragma region Helpers

// Convert network addresses into readable values
namespace NetworkFormat {

    inline uint32_t ToIpv4Number(const IPAddress& address) {
        return (uint32_t(address[0]) << 24) | (uint32_t(address[1]) << 16) |
               (uint32_t(address[2]) << 8) | uint32_t(address[3]);
    }

    inline String FormatIpv4(uint32_t address) {
        return IPAddress(uint8_t(address >> 24), uint8_t(address >> 16),
                         uint8_t(address >> 8), uint8_t(address)).toString();
    }

    inline String MacAddress(const uint8_t* bytes) {
        char text[18];
        snprintf(text, sizeof(text), Messages::Common::FORMAT_MAC, unsigned(bytes[0]), unsigned(bytes[1]),
                 unsigned(bytes[2]), unsigned(bytes[3]), unsigned(bytes[4]), unsigned(bytes[5]));
        return String(text);
    }
}

#pragma endregion Helpers
