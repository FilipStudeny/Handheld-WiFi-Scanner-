#pragma once

#include "constants.h"
#include "pages/Base/page_base.h"
#include "services/TcpConnectService/TcpConnectService.h"
#include "app/ui/target_input/target_input.h"

class DeviceState;
// TCP connection test screen
class TcpPage final : public PageBase {
public:
    TcpPage(Navigation& nav, DeviceState& state)
        : PageBase(nav, Page::Tcp, Messages::Common::MSG_TCP_TEST), deviceState(state) {}
    void Render(Layout&) override;
    void Update() override;
    void OnEnter() override;
    void OnExit() override;
    bool HandleTap(const Point&) override;
    bool HandleBack() override;

private:
    DeviceState& deviceState;
    TcpConnectService tcpConnectService;
    TargetInput targetInput;
    String targetHostname;
    String portText;
    String validationMessage;
    enum class Field { Host, Port };
    Field editingField = Field::Host;
    void EditConnectionTarget(Field field);
    void RunTcpConnectionTest();
};
