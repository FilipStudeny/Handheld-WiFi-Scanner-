#include "app/ui/target_input/target_input_actions.h"
#include "pages/Tools/Tcp/tcp_page.h"
#include <Arduino.h>
#include "constants.h"
#include "app/navigation/navigation.h"
#include "app/state/device_state.h"

#pragma region Lifecycle

void TcpPage::OnEnter() {
    OnExit();
    targetHostname = "";
    portText = String(NetworkConfig::DEFAULT_TCP_PORT);
    if (const auto* connection = deviceState.GetActiveConnection()) {
        targetHostname = connection->gateway.toString();
    }
}
void TcpPage::OnExit() {
    tcpConnectService.ClearTcpTest();
    targetInput.Reset();
    targetHostname = String();
    portText = String();
    validationMessage = "";
    editingField = Field::Host;
}
// Check whether the connection test has finished
void TcpPage::Update() {
    if (tcpConnectService.CheckTcpConnection()) {
        navigation.Refresh();
    }
}

#pragma endregion Lifecycle

#pragma region Actions

void TcpPage::EditConnectionTarget(Field field) {
    if (tcpConnectService.IsBusy()) {
        return;
    }
    editingField = field;
    targetInput.Open();
    navigation.Refresh();
}
// Validate the target and start a TCP connection test
void TcpPage::RunTcpConnectionTest() {
    if (tcpConnectService.IsBusy() || !navigation.CanOpen(Page::Tcp)) {
        return;
    }
    tcpConnectService.ClearTcpTest();
    validationMessage = "";
    uint32_t port = 0;
    for (unsigned i = 0; i < portText.length(); ++i) {
        char c = portText[i];
        if (c < '0' || c > '9') {
            validationMessage = Messages::Tcp::MSG_PORT_MUST_BE_1_65535;
            break;
        }
        port = port * 10 + (c - '0');
        if (port > 65535) {
            validationMessage = Messages::Tcp::MSG_PORT_MUST_BE_1_65535;
            break;
        }
    }
    if (!port) {
        validationMessage = Messages::Tcp::MSG_PORT_MUST_BE_1_65535;
    }
    if (!targetHostname.length()) {
        validationMessage = Messages::Tcp::MSG_ENTER_A_HOST;
    }
    if (!validationMessage.length()) {
        tcpConnectService.TestTcpConnection(targetHostname, uint16_t(port));
    }
    navigation.Refresh();
}

#pragma endregion Actions

#pragma region Rendering

void TcpPage::Render(Layout& layout) {
    if (targetInput.IsOpen()) {
        targetInput.Render(layout, editingField == Field::Port ? Messages::Tcp::MSG_ENTER_TCP_PORT
                                                    : Messages::Common::MSG_ENTER_IPV4_OR_HOSTNAME);
        return;
    }
    const bool busy = tcpConnectService.IsBusy();
    layout.Button(
        Messages::Tcp::MSG_HOST + targetHostname, 28, Colors::PANEL,
        [this]() {
            EditConnectionTarget(Field::Host);
        },
        1, UI::Icon::Edit);
    layout.Row(27)
        .Add(
            Messages::Tcp::MSG_PORT + portText, Colors::PANEL,
            [this]() {
                EditConnectionTarget(Field::Port);
            },
            2, UI::Icon::Edit)
        .Add(
            Messages::Common::MSG_GATEWAY, Colors::PANEL,
            [this]() {
                if (tcpConnectService.IsBusy()) {
                    return;
                }
                if (const auto* c = deviceState.GetActiveConnection()) {
                    targetHostname = c->gateway.toString();
                    tcpConnectService.ClearTcpTest();
                    validationMessage = "";
                    navigation.Refresh();
                }
            },
            1, UI::Icon::Gateway)
        .Build();
    layout.Row(28)
        .Add(
            Messages::Tcp::MSG_TEST, busy ? Colors::PANEL : Colors::GREEN,
            [this]() {
                RunTcpConnectionTest();
            },
            2, UI::Icon::Play)
        .Add(
            Messages::Common::MSG_CANCEL_CLEAR, Colors::PANEL,
            [this]() {
                tcpConnectService.ClearTcpTest();
                validationMessage = "";
                navigation.Refresh();
            },
            1, UI::Icon::Clear)
        .Build();
    auto status = tcpConnectService.GetStatus();
    uint16_t color = status == TcpConnectService::Status::Connected
                         ? Colors::GREEN
                         : (status == TcpConnectService::Status::Idle || busy ? Colors::WHITE : Colors::RED);
    layout.Label(validationMessage.length() ? validationMessage : tcpConnectService.GetMessage(),
                 validationMessage.length() ? Colors::RED : color, 1, 16);
    UI::Table::KeyValue(layout, Messages::Device::MSG_IPV4_ADDRESS,
                        tcpConnectService.GetAddress().toString(), Colors::WHITE, 16);
    UI::Table::KeyValue(layout, Messages::Tcp::MSG_HANDSHAKE,
                        status == TcpConnectService::Status::Connected
                            ? String(tcpConnectService.GetDurationMs()) + Messages::Common::UNIT_MS
                            : String(Messages::Common::MSG_NO_VALUE), Colors::WHITE, 16);
    layout.Label(Messages::Tcp::MSG_TCP_ONLY_NO_TLS_OR_APPLICATION_TEST, Colors::MUTED, 1, 14);
}

#pragma endregion Rendering

#pragma region Input

bool TcpPage::HandleTap(const Point& point) {
    return TargetInputActions::HandleTap(navigation, targetInput, point, editingField == Field::Port ? portText : targetHostname, Messages::Tcp::MSG_ENTER_A_VALUE, [this]() {
        tcpConnectService.ClearTcpTest();
        validationMessage = "";
    });
}
bool TcpPage::HandleBack() {
    return TargetInputActions::Cancel(navigation, targetInput);
}

#pragma endregion Input
