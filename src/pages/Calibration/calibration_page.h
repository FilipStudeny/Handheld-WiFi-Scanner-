#pragma once

#include <Arduino.h>
#include <XPT2046_Touchscreen.h>

#include "types.h"

// Touchscreen calibration and coordinate mapping
namespace Calibration {

    void Initialize();

    void Reset();

    Point MapTouch(const TS_Point& rawTouchPoint);

}
