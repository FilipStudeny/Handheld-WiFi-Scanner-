#include <Arduino.h>
#include "app/application.h"

namespace {
    Application application;
}

// Initialize the application once
void setup() {
    application.Initialize();
}

// Update the application each cycle
void loop() {
    application.Tick();
    delay(1);
}
