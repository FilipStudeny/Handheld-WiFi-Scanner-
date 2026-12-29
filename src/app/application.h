#pragma once

#include "services/WifiService/WifiService.h"
#include "app/state/device_state.h"
#include "app/navigation/navigation.h"
#include "hardware/TouchInput/touch_input.h"

// Coordinates hardware, services and navigation
class Application {
public:
    void Initialize();
    void Tick();

private:
    WifiService wifiService;
    DeviceState deviceState{wifiService};
    Navigation navigation{deviceState};
    TouchInput touchInput;
};
