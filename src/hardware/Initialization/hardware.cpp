#include "hardware/Initialization/hardware.h"
#include "hardware/Devices/Devices.h"
#include "constants.h"
#include "TouchUI/renderer/display.h"

#pragma region Initialization

// Configure SPI, display and touch input
void Hardware::Initialize() {

    const int chipSelectPins[] = {Pins::TFT_CS, Pins::TOUCH_CS};
    for (int pin : chipSelectPins) {

        pinMode(pin, OUTPUT);
        digitalWrite(pin, HIGH);
    }

    SPI.begin(Pins::TFT_SCK, Pins::TFT_MISO, Pins::TFT_MOSI, Pins::TFT_CS);

    tft.begin(DisplayConfig::TFT_HZ);
    tft.setRotation(1);
    UI::Initialize(tft);

    touch.begin(SPI);

    touch.setRotation(0);
}

#pragma endregion Initialization
