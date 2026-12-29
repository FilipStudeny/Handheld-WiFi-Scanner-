#pragma once

#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_ILI9341.h>
#include <XPT2046_Touchscreen.h>

// Shared hardware instances
extern Adafruit_ILI9341 tft;
extern XPT2046_Touchscreen touch;
