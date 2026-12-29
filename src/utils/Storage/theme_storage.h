#pragma once

#include <stdint.h>

// Load and save the accent color
namespace ThemeStorage {
    void LoadColorTheme();
    bool SaveColorTheme(uint16_t color);
}
