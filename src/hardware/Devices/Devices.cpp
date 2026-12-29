#include "hardware/Devices/Devices.h"
#include "constants.h"

#pragma region Device Instances

// Shared display and touch controller instances
Adafruit_ILI9341 tft(&SPI, Pins::TFT_DC, Pins::TFT_CS, Pins::TFT_RST);

XPT2046_Touchscreen touch(Pins::TOUCH_CS);

#pragma endregion Device Instances
