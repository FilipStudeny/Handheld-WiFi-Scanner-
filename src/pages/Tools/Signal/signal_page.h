#pragma once

#include "constants.h"

#include "pages/Base/page_base.h"
#include "app/state/device_state.h"
#include "services/SignalService/SignalService.h"

// Displays signal strength history
class SignalPage final : public PageBase {
public:
    SignalPage(Navigation& navigation, DeviceState& deviceState)
        : PageBase(navigation, Page::Signal, Messages::Signal::MSG_SIGNAL_STRENGTH),
          deviceState(deviceState) {}

    void Render(Layout& layout) override;
    void OnEnter() override;
    void OnExit() override;
    void Update() override;

private:
    DeviceState& deviceState;
    SignalService signalService;
    bool isPageActive = false;
    bool wasWifiConnected = false;

    void DrawHistory(const Rect& area);
    void StartSampling();

    bool RecordSignalSample();
};
