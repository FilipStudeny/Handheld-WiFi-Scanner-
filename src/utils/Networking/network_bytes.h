#pragma once

#include <stddef.h>
#include <stdint.h>

#pragma region Helpers

namespace NetworkBytes {

    // Calculate the checksum for a network packet
    inline uint16_t InternetChecksum(const uint8_t* bytes, size_t length) {
        uint32_t checksumSum = 0;
        while (length >= 2) {
            checksumSum += (uint16_t(bytes[0]) << 8) | bytes[1];
            bytes += 2;
            length -= 2;
        }
        if (length) {

            checksumSum += uint16_t(*bytes) << 8;
        }
        while (checksumSum >> 16) {
            checksumSum = (checksumSum & 0xffffu) + (checksumSum >> 16);
        }

        return uint16_t(~checksumSum);
    }

    // Read a value in network byte order
    inline uint16_t ReadUint16(const uint8_t* bytes, size_t offset = 0) { return (uint16_t(bytes[offset]) << 8) | bytes[offset + 1]; }
    inline void WriteUint16(uint8_t* bytes, size_t offset, uint16_t value) {

        bytes[offset] = uint8_t(value >> 8);
        bytes[offset + 1] = uint8_t(value);
    }
    inline void WriteUint16(uint8_t* bytes, uint16_t value) {
        WriteUint16(bytes, 0, value);
    }
}

#pragma endregion Helpers
