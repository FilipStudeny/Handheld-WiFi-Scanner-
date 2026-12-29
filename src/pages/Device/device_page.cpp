#include "pages/Device/device_page.h"
#include "TouchUI/core/text_utils.h"
#include "hardware/Devices/Devices.h"
#include "constants.h"

#include <esp_ota_ops.h>
#include <esp_timer.h>

#include "app/navigation/navigation.h"
#include "TouchUI/components/layout.h"
#include "TouchUI/components/table.h"
#include "TouchUI/components/card.h"
#include "TouchUI/components/progress_bar.h"
#include "app/ui/signal_style.h"

#pragma region Helpers

namespace {
    String FormatBytes(uint32_t bytes) {
        if (bytes >= 1048576UL) {
            return String(bytes / 1048576.0f, 2) + Messages::Common::UNIT_MIB;
        }
        if (bytes >= 1024UL) {
            return String(bytes / 1024.0f, 1) + Messages::Common::UNIT_KIB;
        }
        return String(bytes) + Messages::Common::UNIT_BYTES;
    }

    String FormatUptime() {

        return UI::FormatUptime(static_cast<uint64_t>(esp_timer_get_time()) / 1000000ULL);
    }

    const char* ConnectionLabel(const WifiDeviceState& wifi) {
        if (wifi.connected) {
            return Messages::Common::MSG_CONNECTED;
        }
        if (wifi.IsConnecting()) {
            return Messages::Common::MSG_CONNECTING;
        }
        switch (wifi.connection) {
            case ConnectionState::Failed:
                return Messages::Common::MSG_CONNECTION_FAILED;
            case ConnectionState::TimedOut:
                return Messages::Device::MSG_TIMED_OUT;
            default:
                return Messages::Common::MSG_NOT_CONNECTED;
        }
    }

    const char* RadioLabel(RadioOperation operation) {
        switch (operation) {
            case RadioOperation::Scanning:
                return Messages::Common::MSG_SCANNING;
            case RadioOperation::Connecting:
                return Messages::Device::MSG_CONNECTING;
            default:
                return Messages::Device::MSG_IDLE;
        }
    }

    const char* ModeLabel(wifi_mode_t mode) {
        switch (mode) {
            case WIFI_MODE_NULL:
                return Messages::Device::MSG_OFF;
            case WIFI_MODE_STA:
                return Messages::Device::MSG_STATION;
            case WIFI_MODE_AP:
                return Messages::Device::MSG_ACCESS_POINT;
            case WIFI_MODE_APSTA:
                return Messages::Device::MSG_STATION_AP;
            default:
                return Messages::Common::MSG_OTHER;
        }
    }

    String AddressText(const IPAddress& address) {
        return address == IPAddress(0, 0, 0, 0) ? String(Messages::Device::MSG_NOT_ASSIGNED)
                                                : address.toString();
    }

    String AvailableText(const String& text) {
        return text.length() ? text : String(Messages::Common::MSG_UNAVAILABLE);
    }

}

#pragma endregion Helpers
#pragma region Lifecycle

void DevicePage::OnEnter() {
    currentView = View::Overview;
    hasMemorySample = false;
}

// Switch between device information screens
void DevicePage::OpenView(View view) {
    currentView = view;
    navigation.Refresh();
}

bool DevicePage::HandleBack() {
    if (currentView == View::Overview) {
        return false;
    }
    OpenView(View::Overview);
    return true;
}

void DevicePage::Update() {

    const bool showsWifi =
        currentView == View::Overview || currentView == View::Wifi || currentView == View::Addresses;
    if ((showsWifi && displayedWifiSnapshotChangeCount != deviceState.GetWifiSnapshotChangeCount()) ||
        millis() - lastRenderedAtMs >= REFRESH_INTERVAL_MS) {
        navigation.Refresh();
    }
}

// Collect current memory usage
void DevicePage::SampleMemory() {
    const uint32_t now = millis();
    if (hasMemorySample && now - lastMemorySampleAtMs < REFRESH_INTERVAL_MS) {
        return;
    }
    hasMemorySample = true;
    lastMemorySampleAtMs = now;

    heap = {ESP.getHeapSize(), ESP.getFreeHeap(), ESP.getMinFreeHeap(), ESP.getMaxAllocHeap()};

    psram = {ESP.getPsramSize(), ESP.getFreePsram(), ESP.getMinFreePsram(), ESP.getMaxAllocPsram()};
}

// Read device storage information
void DevicePage::LoadStorageInfo() {
    if (hasStorageInfo) {
        return;
    }
    sketchSize = ESP.getSketchSize();
    const esp_partition_t* partition = esp_ota_get_running_partition();

    appPartitionSize = partition ? partition->size : 0;
    hasStorageInfo = true;
}

#pragma endregion Lifecycle

#pragma region Rendering

void DevicePage::Render(Layout& layout) {
    displayedWifiSnapshotChangeCount = deviceState.GetWifiSnapshotChangeCount();
    lastRenderedAtMs = millis();

    switch (currentView) {
        case View::Overview:
            RenderOverview(layout);
            break;
        case View::Wifi:
            RenderWifi(layout);
            break;
        case View::Addresses:
            RenderAddresses(layout);
            break;
        case View::Memory:
            RenderMemory(layout);
            break;
        case View::System:
            RenderSystem(layout);
            break;
    }
}

void DevicePage::RenderSectionHeader(Layout& layout, const char* title) {
    layout.Row(26, {{Messages::Device::MSG_OVERVIEW, Colors::PANEL,
                     [this]() {
                         OpenView(View::Overview);
                     },
                     1, UI::Icon::Back},
                    {title, Colors::Accent(), nullptr, 2}});
}

void DevicePage::RenderOverview(Layout& layout) {
    const auto& wifi = deviceState.GetWifiState();
    const auto* connection = deviceState.GetActiveConnection();
    SampleMemory();

    String wifiSummary = ConnectionLabel(wifi);
    if (connection) {

        wifiSummary = UI::FormatDisplayText(connection->ssid, 23) + Messages::Common::SEPARATOR_PIPE +
                      String(connection->rssi) + Messages::Common::UNIT_DBM;
    }
    UI::Card(layout, Messages::Common::MSG_WI_FI_CONNECTION, wifiSummary, UI::Icon::Wifi,
                connection ? UI::SignalColor(connection->rssi) : Colors::MUTED, [this]() {
                    OpenView(View::Wifi);
                });

    UI::Card(layout, Messages::Device::MSG_NETWORK_ADDRESSES,
                connection ? String(Messages::Common::MSG_IP) + AddressText(connection->ip)
                           : String(Messages::Device::MSG_NO_ACTIVE_CONNECTION),
                UI::Icon::Globe, connection ? Colors::WHITE : Colors::MUTED, [this]() {
                    OpenView(View::Addresses);
                });

    String memorySummary = String(Messages::Device::MSG_HEAP_FREE) + FormatBytes(heap.free);
    if (psram.total) {
        memorySummary += Messages::Device::MSG_PSRAM + FormatBytes(psram.free);
    }
    UI::Card(layout, Messages::Device::MSG_MEMORY, memorySummary, UI::Icon::Graph, Colors::WHITE,
                [this]() {
                    OpenView(View::Memory);
                });

    UI::Card(layout, Messages::Device::MSG_SYSTEM,
                String(ESP.getChipModel()) + Messages::Common::SEPARATOR_PIPE + String(ESP.getCpuFreqMHz()) +
                    Messages::Common::UNIT_MHZ_SEPARATOR + FormatUptime(),
                UI::Icon::Device, Colors::WHITE, [this]() {
                    OpenView(View::System);
                });
}

void DevicePage::RenderWifi(Layout& layout) {
    RenderSectionHeader(layout, Messages::Common::MSG_WI_FI);
    const auto& wifi = deviceState.GetWifiState();
    const auto& service = deviceState.GetWiFiService();
    const auto* connection = deviceState.GetActiveConnection();

    UI::Table::KeyValue(layout, Messages::Device::MSG_STATUS, ConnectionLabel(wifi),
            connection ? Colors::GREEN : Colors::MUTED);
    UI::Table::KeyValue(layout,
            connection || !wifi.IsConnecting() ? Messages::Device::MSG_SSID
                                               : Messages::Device::MSG_TARGET_SSID,
            connection            ? AvailableText(connection->ssid)
            : wifi.IsConnecting() ? AvailableText(service.GetTargetSSID())
                                  : String(Messages::Common::MSG_DASH));
    UI::Table::KeyValue(layout, Messages::Common::MSG_SIGNAL,
            connection ? String(connection->rssi) + Messages::Common::UNIT_DBM_SLASH +
                             SignalStrength::Quality(connection->rssi)
                       : String(Messages::Common::MSG_DASH),
            connection ? UI::SignalColor(connection->rssi) : Colors::MUTED);
    UI::Table::KeyValue(layout, Messages::Device::MSG_BAND_CHANNEL,
            connection ? String(WifiService::GetFrequencyBandName(connection->channel)) +
                             Messages::Common::SEPARATOR_SLASH + String(connection->channel)
                       : String(Messages::Common::MSG_DASH));
    UI::Table::KeyValue(layout, Messages::Device::MSG_RADIO_OPERATION, RadioLabel(wifi.radio));
    UI::Table::KeyValue(layout, Messages::Device::MSG_WI_FI_MODE, ModeLabel(service.GetMode()));
    UI::Table::KeyValue(layout, Messages::Device::MSG_AUTO_RECONNECT,
            service.IsAutoReconnectEnabled() ? Messages::Device::MSG_ENABLED : Messages::Device::MSG_DISABLED);
    UI::Table::KeyValue(layout, Messages::Device::MSG_SAVED_NETWORKS,
            String(static_cast<unsigned int>(service.GetRememberedNetworks().size())));
}

void DevicePage::RenderAddresses(Layout& layout) {
    RenderSectionHeader(layout, Messages::Device::MSG_ADDRESSES);
    const auto* connection = deviceState.GetActiveConnection();
    UI::Table::KeyValue(layout, Messages::Device::MSG_STATUS,
            connection ? Messages::Common::MSG_CONNECTED : Messages::Common::MSG_NOT_CONNECTED,
            connection ? Colors::GREEN : Colors::MUTED);
    UI::Table::KeyValue(layout, Messages::Device::MSG_IPV4_ADDRESS,
            connection ? AddressText(connection->ip) : String(Messages::Common::MSG_DASH));
    UI::Table::KeyValue(layout, Messages::Common::MSG_GATEWAY,
            connection ? AddressText(connection->gateway) : String(Messages::Common::MSG_DASH));
    UI::Table::KeyValue(layout, Messages::Device::MSG_SUBNET_MASK,
            connection ? AddressText(connection->subnet) : String(Messages::Common::MSG_DASH));
    UI::Table::KeyValue(layout, Messages::Device::MSG_PRIMARY_DNS,
            connection ? AddressText(connection->dns) : String(Messages::Common::MSG_DASH));
    UI::Table::KeyValue(layout, Messages::Device::MSG_STATION_MAC,
            connection ? AvailableText(connection->mac) : String(Messages::Common::MSG_DASH));
    UI::Table::KeyValue(layout, Messages::Device::MSG_AP_BSSID,
            connection ? AvailableText(connection->bssid) : String(Messages::Common::MSG_DASH));
    if (!connection) {
        layout.Label(Messages::Device::MSG_CONNECT_TO_WI_FI_TO_VIEW_LINK_ADDRESSES, Colors::MUTED, 1, 16);
    }
}

void DevicePage::RenderMemoryUsage(Layout& layout, const char* title, const MemoryInfo& memory) {
    const uint32_t used = memory.total > memory.free ? memory.total - memory.free : 0;
    const unsigned int percent =
        memory.total ? static_cast<unsigned int>(static_cast<uint64_t>(used) * 100 / memory.total) : 0;
    const String summary = memory.total ? FormatBytes(used) + Messages::Common::SEPARATOR_SLASH +
                                              FormatBytes(memory.total) + Messages::Device::MSG_USED +
                                              String(percent) + Messages::Common::UNIT_PERCENT_CLOSE
                                        : String(Messages::Device::MSG_UNAVAILABLE_OR_NOT_ENABLED);
    const uint16_t color = percent >= 90 ? Colors::RED :
                           percent >= 75 ? Colors::FAIR_SIGNAL_COLOR : Colors::Accent();
    UI::ProgressBar(layout, title, summary, memory.total ? static_cast<int>(percent) : 0, color);
}

void DevicePage::RenderMemory(Layout& layout) {
    RenderSectionHeader(layout, Messages::Device::MSG_MEMORY);
    SampleMemory();

    RenderMemoryUsage(layout, Messages::Device::MSG_INTERNAL_HEAP, heap);
    UI::Table::KeyValue(layout, Messages::Device::MSG_FREE_MIN_FREE,
            FormatBytes(heap.free) + Messages::Common::SEPARATOR_SLASH + FormatBytes(heap.minimumFree));
    UI::Table::KeyValue(layout, Messages::Device::MSG_LARGEST_BLOCK, FormatBytes(heap.largestBlock));

    RenderMemoryUsage(layout, Messages::Device::MSG_EXTERNAL_PSRAM, psram);
    UI::Table::KeyValue(layout, Messages::Device::MSG_FREE_MIN_FREE,
            psram.total
                ? FormatBytes(psram.free) + Messages::Common::SEPARATOR_SLASH + FormatBytes(psram.minimumFree)
                : String(Messages::Common::MSG_DASH));
    UI::Table::KeyValue(layout, Messages::Device::MSG_LARGEST_BLOCK,
            psram.total ? FormatBytes(psram.largestBlock) : String(Messages::Common::MSG_DASH));
}

void DevicePage::RenderSystem(Layout& layout) {
    RenderSectionHeader(layout, Messages::Device::MSG_SYSTEM);
    LoadStorageInfo();

    UI::Table::KeyValue(layout, Messages::Device::MSG_CHIP,
            String(ESP.getChipModel()) + Messages::Device::MSG_REV + String(ESP.getChipRevision()));
    UI::Table::KeyValue(layout, Messages::Device::MSG_CPU,
            String(ESP.getChipCores()) + Messages::Device::MSG_CORE_S + String(ESP.getCpuFreqMHz()) +
                Messages::Common::UNIT_MHZ);
    UI::Table::KeyValue(layout, Messages::Device::MSG_UPTIME, FormatUptime());
    UI::Table::KeyValue(layout, Messages::Device::MSG_ESP_IDF, ESP.getSdkVersion());
    UI::Table::KeyValue(layout, Messages::Device::MSG_FLASH_CAPACITY, FormatBytes(ESP.getFlashChipSize()));
    const uint32_t flashSpeed = ESP.getFlashChipSpeed();
    UI::Table::KeyValue(layout, Messages::Device::MSG_FLASH_SPEED,
            flashSpeed ? String(flashSpeed / 1000000UL) + Messages::Common::UNIT_MHZ
                       : String(Messages::Common::MSG_UNKNOWN));
    UI::Table::KeyValue(layout, Messages::Device::MSG_FIRMWARE_IMAGE,
            sketchSize ? FormatBytes(sketchSize) : String(Messages::Common::MSG_UNKNOWN));
    UI::Table::KeyValue(layout, Messages::Device::MSG_RUNNING_APP_SLOT,
            appPartitionSize ? FormatBytes(appPartitionSize) : String(Messages::Common::MSG_UNKNOWN));
}

#pragma endregion Rendering
