#include "pages/Tools/Menu/tools_page.h"
#include "constants.h"
#include "app/navigation/navigation.h"
#include "TouchUI/components/menu_grid.h"

#pragma region Menu Configuration

// Available diagnostic tools
namespace {
    struct ToolLink {
        Page page;
        const char* title;
        UI::Icon icon;
    };

    constexpr ToolLink TOOL_LINKS[] = {
        {Page::Ping, Messages::Common::MSG_PING, UI::Icon::Ping},
        {Page::Traceroute, Messages::Common::MSG_TRACEROUTE, UI::Icon::Route},
        {Page::Signal, Messages::Common::MSG_SIGNAL, UI::Icon::Signal},
        {Page::Dns, Messages::Common::MSG_DNS_LOOKUP, UI::Icon::Globe},
        {Page::Health, Messages::Common::MSG_HEALTH, UI::Icon::Check},
        {Page::Tcp, Messages::Common::MSG_TCP_TEST, UI::Icon::Target},
        {Page::Lan, Messages::Tools::MSG_LAN_DISCOVERY, UI::Icon::Scan},
        {Page::Activity, Messages::Tools::MSG_WIFI_ACTIVITY, UI::Icon::PacketCount},
        {Page::ChannelAnalyzer, Messages::Common::MSG_CHANNELS, UI::Icon::Channels},
        {Page::Subnet, Messages::Common::MSG_SUBNET, UI::Icon::List},
        {Page::Locator, Messages::Tools::MSG_AP_LOCATOR, UI::Icon::Target},
        {Page::Events, Messages::Tools::MSG_EVENT_LOG, UI::Icon::List}
    };
}

#pragma endregion Menu Configuration

#pragma region Rendering

void ToolsPage::Render(Layout& layout) {
    renderedWifiConnected = navigation.CanOpen(Page::Ping);
    std::vector<Layout::ButtonItem> items;
    items.reserve(sizeof(TOOL_LINKS) / sizeof(TOOL_LINKS[0]));

    for (const auto& tool : TOOL_LINKS) {
        if (!navigation.CanOpen(tool.page)) {
            continue;
        }
        const Page destination = tool.page;
        items.emplace_back(tool.title, Colors::PANEL, [this, destination]() {
            navigation.Open(destination);
        }, 2, tool.icon);
    }

    UI::MenuGrid(layout, items, 2, 29);
    if (!renderedWifiConnected) {
        layout.Label(Messages::Tools::MSG_CONNECT_TO_WIFI_FOR_MORE_TOOLS, Colors::MUTED, 1, 16);
        layout.Button(Messages::Tools::MSG_CONNECT_TO_WIFI, 30, Colors::PANEL, [this]() {
            navigation.Open(Page::Wifi);
        }, 2, UI::Icon::Wifi);
    }
}

#pragma endregion Rendering

#pragma region Update

// Refresh the menu when connection state changes
void ToolsPage::Update() {
    if (renderedWifiConnected != navigation.CanOpen(Page::Ping)) {
        navigation.Refresh();
    }
}

#pragma endregion Update
