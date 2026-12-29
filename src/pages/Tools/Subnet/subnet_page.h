#pragma once

#include "constants.h"
#include "pages/Base/page_base.h"
#include "app/ui/target_input/target_input.h"

class DeviceState;
// IPv4 subnet calculator screen
class SubnetPage final : public PageBase {
public:
    SubnetPage(Navigation& nav, DeviceState& state)
        : PageBase(nav, Page::Subnet, Messages::Common::MSG_SUBNET), deviceState(state) {}
    void Render(Layout&) override;
    void OnEnter() override;
    void OnExit() override;
    bool HandleTap(const Point&) override;
    bool HandleBack() override;
    void Update() override;

private:
    DeviceState& deviceState;
    TargetInput targetInput;
    String addressText;
    bool wifiAvailable = false;
    void UseConnectedNetworkSubnet();
};
