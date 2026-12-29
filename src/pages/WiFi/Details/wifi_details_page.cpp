#include "pages/WiFi/Details/wifi_details_page.h"
#include "app/navigation/navigation.h"
#include "TouchUI/components/layout.h"
#include "TouchUI/components/table.h"
#include "app/ui/signal_style.h"
#include "TouchUI/renderer/ui.h"

#pragma region Lifecycle

void WifiDetailsPage::OnEnter() {
    currentView = View::Network;
    statusMessage = String();
    deviceState.RefreshWifiState(true);
}

void WifiDetailsPage::OnExit() {

    keyboard.Reset(true);
    selectedNetwork = {};
    origin = Page::Wifi;
    currentView = View::Network;
    statusMessage = String();
}

void WifiDetailsPage::Update() {
    if (displayedWifiSnapshotChangeCount != deviceState.GetWifiSnapshotChangeCount() ||
        displayedWifiStateChangeCount != wifiService.GetWifiStateChangeCount()) {
        navigation.Refresh();
    }
}

#pragma endregion Lifecycle

#pragma region Helpers

// Match the selected network by SSID and BSSID
bool WifiDetailsPage::MatchesSelectedNetwork(const String& ssid, const String& bssid) const {

    return selectedNetwork.ssid.length() && selectedNetwork.ssid == ssid &&
           (!selectedNetwork.bssid.length() || selectedNetwork.bssid == bssid);
}

bool WifiDetailsPage::IsSelectedConnected() const {
    const auto* info = deviceState.GetActiveConnection();
    return info && !deviceState.GetWifiState().IsConnecting() && MatchesSelectedNetwork(info->ssid, info->bssid);
}

bool WifiDetailsPage::IsSelectedTarget() const {
    return MatchesSelectedNetwork(wifiService.GetTargetSSID(), wifiService.GetTargetBSSID());
}

bool WifiDetailsPage::IsSelectedRetryPending() const {
    const auto& state = deviceState.GetWifiState();

    return !state.connected && !state.IsConnecting() && wifiService.HasReconnectTarget() &&
           selectedNetwork.ssid.length() && wifiService.GetReconnectSSID() == selectedNetwork.ssid;
}

const char* WifiDetailsPage::GetConnectionStatusText() const {
    const auto& state = deviceState.GetWifiState();
    if (IsSelectedConnected()) {
        return Messages::Common::MSG_CONNECTED;
    }
    if (IsSelectedTarget() && state.IsConnecting()) {
        return wifiService.IsAutoReconnecting() ? Messages::WiFi::MSG_RECONNECTING
                                                : Messages::Common::MSG_CONNECTING;
    }
    if (IsSelectedRetryPending()) {
        return Messages::WiFi::MSG_WAITING_TO_RECONNECT;
    }
    if (IsSelectedTarget()) {
        if (state.connection == ConnectionState::Failed) {
            return Messages::Common::MSG_CONNECTION_FAILED;
        }
        if (state.connection == ConnectionState::TimedOut) {
            return Messages::Common::MSG_CONNECTION_TIMED_OUT;
        }
    }
    return Messages::Common::MSG_NOT_CONNECTED;
}

#pragma endregion Helpers

#pragma region Actions

void WifiDetailsPage::PrepareNetwork(const WifiEntry& network, Page source) {
    selectedNetwork = network;
    origin = source;
}

void WifiDetailsPage::ShowView(View nextView) {
    if (currentView == View::Password && nextView != View::Password) {
        keyboard.Reset(true);
    }
    currentView = nextView;
    statusMessage = String();
    navigation.Refresh();
}

void WifiDetailsPage::ShowConnectionProgress() {
    deviceState.RefreshWifiState(true);
    ShowView(View::Network);
}

// Choose how to connect to the selected network
void WifiDetailsPage::TryToConnectToSelectedNetwork() {
    deviceState.RefreshWifiState(true);
    if (deviceState.GetWifiState().radio != RadioOperation::Idle || IsSelectedConnected()) {
        navigation.Refresh();
        return;
    }

    const auto state = deviceState.GetWifiState().connection;
    const bool failed = IsSelectedTarget() &&
                        (state == ConnectionState::Failed || state == ConnectionState::TimedOut);

    if (!failed && wifiService.CanConnectToRememberedNetwork(selectedNetwork)) {
        ConnectUsingSavedPassword();
    } else if (selectedNetwork.auth == WIFI_AUTH_OPEN) {
        ConnectToSelectedNetwork();
    } else {
        OpenPasswordInput();
    }
}

void WifiDetailsPage::ConnectUsingSavedPassword() {

    if (!wifiService.ConnectToRememberedNetwork(selectedNetwork)) {
        statusMessage = Messages::WiFi::MSG_CANNOT_START_SAVED_CONNECTION;
        navigation.Refresh();
        return;
    }
    ShowConnectionProgress();
}

void WifiDetailsPage::ConnectToSelectedNetwork() {
    const String emptyPassword;
    const String& password = selectedNetwork.auth == WIFI_AUTH_OPEN ? emptyPassword : keyboard.GetText();

    if (selectedNetwork.auth != WIFI_AUTH_OPEN && !WifiService::IsPasswordValid(password)) {
        statusMessage = Messages::WiFi::MSG_USE_8_63_CHARS_OR_64_HEX;
        navigation.Refresh();
        return;
    }

    if (!wifiService.ConnectToNetwork(selectedNetwork, password)) {
        statusMessage = Messages::WiFi::MSG_CANNOT_START_CONNECTION;
        navigation.Refresh();
        return;
    }
    ShowConnectionProgress();
}

void WifiDetailsPage::DisconnectSelectedNetwork() {
    deviceState.RefreshWifiState(true);
    const auto& state = deviceState.GetWifiState();
    if (state.IsScanning() || !(IsSelectedConnected() ||
                                (state.IsConnecting() && IsSelectedTarget()) ||
                                IsSelectedRetryPending())) {
        navigation.Refresh();
        return;
    }

    statusMessage = wifiService.DisconnectFromNetwork() ? String() : String(Messages::WiFi::MSG_DISCONNECT_FAILED);
    deviceState.RefreshWifiState(true);
    navigation.Refresh();
}

void WifiDetailsPage::ForgetSelectedNetwork() {

    if (!wifiService.ForgetNetwork(selectedNetwork.ssid)) {
        statusMessage = Messages::WiFi::MSG_COULD_NOT_FORGET_NETWORK;
        navigation.Refresh();
        return;
    }
    deviceState.RefreshWifiState(true);
    if (origin == Page::WifiRemembered) {
        navigation.Back();
        return;
    }
    statusMessage = String();
    navigation.Refresh();
}

// Open the keyboard for the network password
void WifiDetailsPage::OpenPasswordInput() {
    keyboard.Reset(true, 64);
    ShowView(View::Password);
}

#pragma endregion Actions

#pragma region Input

bool WifiDetailsPage::HandleTap(const Point& point) {
    if (currentView == View::Password) {
        switch (keyboard.HandleTap(point)) {
            case Keyboard::Result::Changed:
                statusMessage = String();
                navigation.Refresh();
                return true;
            case Keyboard::Result::Submit:
                ConnectToSelectedNetwork();
                return true;
            default:
                return false;
        }
    }
    return false;
}

bool WifiDetailsPage::HandleBack() {
    if (currentView == View::Password) {
        ShowView(View::Network);
        return true;
    }
    return false;
}

#pragma endregion Input

#pragma region Rendering

void WifiDetailsPage::Render(Layout& layout) {
    displayedWifiSnapshotChangeCount = deviceState.GetWifiSnapshotChangeCount();
    displayedWifiStateChangeCount = wifiService.GetWifiStateChangeCount();
    if (currentView == View::Password) {
        RenderPassword(layout);
    } else {
        RenderNetworkDetails(layout);
    }
}

// Show network details and available connection actions
void WifiDetailsPage::RenderNetworkDetails(Layout& layout) {
    const auto& state = deviceState.GetWifiState();
    const bool saved = wifiService.IsNetworkRemembered(selectedNetwork.ssid);
    const bool supported = selectedNetwork.auth == WIFI_AUTH_OPEN ||
                           WifiService::SupportsPassword(selectedNetwork.auth);
    const bool busy = state.radio != RadioOperation::Idle;
    const bool connected = IsSelectedConnected();
    const bool connecting = state.IsConnecting() && IsSelectedTarget();
    const bool waitingForRetry = IsSelectedRetryPending();
    const bool failed = IsSelectedTarget() &&
                        (state.connection == ConnectionState::Failed || state.connection == ConnectionState::TimedOut);
    const bool canDisconnect = !state.IsScanning() && (connected || connecting || waitingForRetry);
    const bool canConnect = supported && selectedNetwork.ssid.length() && !busy && !connected && !waitingForRetry;

    layout.Label(UI::FormatDisplayText(selectedNetwork.ssid, 25), Colors::WHITE, 2, 18);
    layout.Label(statusMessage.length() ? statusMessage : String(GetConnectionStatusText()),
                 statusMessage.length() || failed ? Colors::RED : connected ? Colors::GREEN : Colors::MUTED,
                 1, 8);
    UI::Table::KeyValue(layout, Messages::WiFi::MSG_SECURITY_LABEL,
                        String(WifiService::GetAuthenticationName(selectedNetwork.auth)) +
                            (saved ? Messages::WiFi::MSG_REMEMBERED : Messages::WiFi::MSG_NOT_SAVED),
                        saved ? Colors::GREEN : Colors::WHITE, 12);

    const int32_t channel = connected ? state.info.channel : selectedNetwork.channel;
    const int32_t rssi = connected ? state.info.rssi : selectedNetwork.rssi;
    const String bssid = connected ? state.info.bssid : selectedNetwork.bssid;
    UI::Table::KeyValue(layout, Messages::Common::MSG_SIGNAL,
                        channel ? String(rssi) + Messages::Common::UNIT_DBM_SEPARATOR +
                                      WifiService::GetFrequencyBandName(channel) + Messages::Common::SEPARATOR_CHANNEL_UPPER +
                                      String(channel) : String(Messages::WiFi::MSG_NOT_SCANNED_LABEL),
                        channel ? UI::SignalColor(rssi) : Colors::MUTED, 12);
    UI::Table::KeyValue(layout, Messages::Device::MSG_AP_BSSID,
                        bssid.length() ? bssid : String(Messages::Common::MSG_UNAVAILABLE),
                        Colors::WHITE, 12);

    if (connected) {
        const auto& info = state.info;
        const UI::Table::Columns addressColumns{{13}, {37}, {13}, {37}};
        UI::Table::Row(layout, 12, addressColumns,
                       {{Messages::Common::MSG_IP, Colors::MUTED}, {info.ip.toString()},
                        {Messages::WiFi::MSG_GATEWAY_SHORT, Colors::MUTED}, {info.gateway.toString()}});
        UI::Table::Row(layout, 12, addressColumns,
                       {{Messages::WiFi::MSG_MASK_SHORT, Colors::MUTED}, {info.subnet.toString()},
                        {Messages::WiFi::MSG_DNS_SHORT, Colors::MUTED}, {info.dns.toString()}});
        UI::Table::KeyValue(layout, Messages::Device::MSG_STATION_MAC, info.mac, Colors::WHITE, 12);
    } else {
        layout.Label(connecting ? Messages::WiFi::MSG_WAITING_FOR_THE_ACCESS_POINT
                     : waitingForRetry ? Messages::WiFi::MSG_AUTOMATIC_RETRY_SCHEDULED
                     : !supported ? Messages::WiFi::MSG_AUTHENTICATION_NOT_SUPPORTED
                     : failed ? Messages::WiFi::MSG_CHECK_THE_PASSWORD_AND_SIGNAL_STRENGTH
                     : busy ? Messages::WiFi::MSG_RADIO_BUSY
                     : Messages::WiFi::MSG_SELECT_A_NETWORK_TO_CONNECT,
                     !supported || failed ? Colors::RED : Colors::MUTED, 1, 12);
        layout.Space(16);
        layout.Space(16);
    }

    const char* actionText = connected ? Messages::WiFi::MSG_DISCONNECT
                             : connecting ? Messages::Common::MSG_CANCEL
                             : waitingForRetry ? Messages::WiFi::MSG_STOP_RETRY
                             : failed ? Messages::WiFi::MSG_RETRY : Messages::WiFi::MSG_CONNECT;
    layout.Row(24, {{Messages::WiFi::MSG_REFRESH, Colors::PANEL, [this]() {
                         deviceState.RefreshWifiState(true);
                         navigation.Refresh();
                     }, 1, UI::Icon::Refresh},
                    {actionText, canDisconnect ? Colors::RED : canConnect ? Colors::GREEN : Colors::PANEL,
                     canDisconnect ? Layout::Action([this]() { DisconnectSelectedNetwork(); })
                                   : canConnect ? Layout::Action([this]() { TryToConnectToSelectedNetwork(); })
                                                : Layout::Action(),
                     1, connected ? UI::Icon::Disconnect : connecting || waitingForRetry ? UI::Icon::Stop
                                                                                         : UI::Icon::Wifi}});
    layout.Row(24, {{Messages::WiFi::MSG_FORGET, saved && !busy ? Colors::RED : Colors::PANEL,
                     saved && !busy ? Layout::Action([this]() { ForgetSelectedNetwork(); }) : Layout::Action(),
                     1, UI::Icon::Clear},
                    {Messages::WiFi::MSG_CHANGE_PASSWORD, Colors::PANEL,
                     saved && supported && !busy && !waitingForRetry && selectedNetwork.auth != WIFI_AUTH_OPEN
                         ? Layout::Action([this]() { OpenPasswordInput(); }) : Layout::Action(),
                     1, UI::Icon::Lock}});
}

void WifiDetailsPage::RenderPassword(Layout& layout) {
    keyboard.Render(layout, Messages::Common::MSG_NETWORK + UI::FormatDisplayText(selectedNetwork.ssid, 39),
                    statusMessage);
}

#pragma endregion Rendering
