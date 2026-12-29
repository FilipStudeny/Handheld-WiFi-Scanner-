#pragma once

#include "constants.h"
#include "pages/Base/page_base.h"
#include "app/state/device_state.h"
#include "services/DnsResolver/DnsResolver.h"
#include "app/ui/target_input/target_input.h"

// DNS lookup screen
class DnsPage final : public PageBase {
public:
    DnsPage(Navigation& navigation, DeviceState& deviceState)
        : PageBase(navigation, Page::Dns, Messages::Common::MSG_DNS_LOOKUP), deviceState(deviceState) {}
    void Render(Layout& layout) override;
    void OnEnter() override;
    void OnExit() override;
    void Update() override;
    bool HandleTap(const Point& point) override;
    bool HandleBack() override;

private:
    DeviceState& deviceState;

    DnsResolver resolver;
    TargetInput targetInput;
    String targetHostname;
    bool isPageActive = false;
    bool wasWifiConnected = false;
    uint32_t lookupStartedAtMs = 0;
    uint32_t lookupDurationMs = 0;
    void ResetPageState();
};
