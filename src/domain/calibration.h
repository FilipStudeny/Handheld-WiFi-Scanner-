#pragma once

#include <stdint.h>

namespace CalibrationMath {

    // Stored touch calibration coefficients
    struct CalibrationData {
        float screenXFromRawX;
        float screenXFromRawY;
        float screenXOffset;

        float screenYFromRawX;
        float screenYFromRawY;
        float screenYOffset;

        uint32_t magic;
    };
}
