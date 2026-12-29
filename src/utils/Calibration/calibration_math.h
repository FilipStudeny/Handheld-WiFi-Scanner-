#pragma once

#include "types.h"
#include <stdint.h>

#pragma region Helpers

// Math used to calibrate the touchscreen
namespace CalibrationMath {

    bool SolveAffineTransform(const RawPoint* calibrationSamples, const Point* calibrationTargets,
                              int sampleCount, uint32_t formatMagic, CalibrationData& output);
}

#pragma endregion Helpers
