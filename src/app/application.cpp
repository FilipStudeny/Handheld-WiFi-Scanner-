#include "app/application.h"
#include "hardware/Initialization/hardware.h"
#include "pages/Calibration/calibration_page.h"
#include "utils/Storage/theme_storage.h"

// Initialize hardware, settings and the home page
void Application::Initialize() {
    delay(400);
    Hardware::Initialize();
    ThemeStorage::LoadColorTheme();
    Calibration::Initialize();
    touchInput.Reset();
    wifiService.Initialize();
    deviceState.RefreshWifiState(true);
    navigation.Open(Page::Home);
}

void Application::Tick() {
    // Update the WiFi service before reading device state
    wifiService.UpdateWifiState();
    deviceState.RefreshWifiState();

    TouchGesture gesture{};
    if (touchInput.ReadTouchGesture(gesture)) {
        if (gesture.swipe) {
            navigation.HandleSwipe(gesture.start, gesture.end);
        } else {
            navigation.HandleTap(gesture.end);
        }
    }

    // Skip page updates while the user is touching the screen
    if (!touchInput.IsActive()) {
        navigation.Update();
    }
}
