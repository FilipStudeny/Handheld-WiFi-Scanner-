#pragma once

#include <stdint.h>
#include <stddef.h>

// SPI, display and touch pin assignments
namespace Pins {

    constexpr int TFT_SCK = 13;

    constexpr int TFT_MOSI = 23;

    constexpr int TFT_MISO = 5;
    constexpr int TFT_CS = 14;
    constexpr int TFT_DC = 2;

    constexpr int TFT_RST = 4;

    constexpr int TOUCH_CS = 8;
}

// Screen size and SPI speed
namespace DisplayConfig {

    constexpr int SW = 320;
    constexpr int SH = 240;

    constexpr uint32_t TFT_HZ = 20000000;
}
