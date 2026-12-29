#pragma once

#include "constants.h"
#include "pages/Base/page_base.h"
#include "services/PingService/PingService.h"
#include "services/TcpConnectService/TcpConnectService.h"

class DeviceState;
class HealthPage final : public PageBase {
public:
    HealthPage(Navigation& nav, DeviceState& state)
        : PageBase(nav, Page::Health, Messages::Common::MSG_HEALTH), deviceState(state) {}
    void Render(Layout&) override;
    void Update() override;
    void OnEnter() override;
    void OnExit() override;

private:
    // Current stage of the network health check
    enum class Stage { Idle, Gateway, Internet, Dns, Done };
    DeviceState& deviceState;
    PingService pingService;
    TcpConnectService tcpConnectService;
    DnsResolver dnsResolver;
    Stage currentTestStage = Stage::Idle;
    struct Result {
        String text;
        uint16_t color;
        Result(const String& text = Messages::Health::MSG_NOT_TESTED, uint16_t color = 0)
            : text(text), color(color) {}
    };
    Result localAddressResult;
    Result gatewayPingResult;
    Result internetConnectionResult;
    Result dnsTestResult;
    void RunNetworkHealthCheck();
    void ClearHealthCheckResults();
    void TestInternetConnection();
    void TestDnsResolution();
    bool IsBusy() const { return currentTestStage == Stage::Gateway || currentTestStage == Stage::Internet || currentTestStage == Stage::Dns; }
};
