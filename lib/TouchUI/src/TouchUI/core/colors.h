#pragma once

#include <stdint.h>
#include <stddef.h>

namespace UI {
// Shared RGB565 color palette
namespace Colors {
    constexpr uint16_t BG = 0x1082;
    constexpr uint16_t PANEL = 0x2145;
    constexpr uint16_t WHITE = 0xFFFF;
    constexpr uint16_t MUTED = 0xAD55;
    constexpr uint16_t GREEN = 0x3666;
    constexpr uint16_t RED = 0xE986;
    constexpr uint16_t BLUE = 0x249F;
    constexpr uint16_t GRID = 0x39E7;
    constexpr uint16_t BORDER = 0x4209;
    constexpr uint16_t DARK_TEXT = 0x0841;
    constexpr uint16_t FAIR_SIGNAL_COLOR = 0xFEC0;
    inline uint16_t& Accent() {
        static uint16_t accent = BLUE;
        return accent;
    }
}

}
