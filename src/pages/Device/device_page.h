#pragma once

#include "constants.h"

#include "pages/Base/page_base.h"
#include "app/state/device_state.h"

// Displays hardware and network information
class DevicePage final : public PageBase {
public:
    DevicePage(Navigation& navigation, DeviceState& deviceState)
        : PageBase(navigation, Page::Device, Messages::Common::MSG_DEVICE), deviceState(deviceState) {}

    void OnEnter() override;
    void Render(Layout& layout) override;
    void Update() override;
    bool HandleBack() override;

private:
    enum class View { Overview, Wifi, Addresses, Memory, System };

    struct MemoryInfo {
        uint32_t total = 0;
        uint32_t free = 0;
        uint32_t minimumFree = 0;
        uint32_t largestBlock = 0;
    };

    static constexpr uint32_t REFRESH_INTERVAL_MS = 1000;

    DeviceState& deviceState;
    View currentView = View::Overview;
    uint32_t displayedWifiSnapshotChangeCount = 0;
    uint32_t lastRenderedAtMs = 0;

    MemoryInfo heap;
    MemoryInfo psram;
    uint32_t lastMemorySampleAtMs = 0;
    bool hasMemorySample = false;

    uint32_t sketchSize = 0;
    uint32_t appPartitionSize = 0;
    bool hasStorageInfo = false;

    void OpenView(View view);

    void SampleMemory();

    void LoadStorageInfo();

    void RenderOverview(Layout& layout);

    void RenderWifi(Layout& layout);

    void RenderAddresses(Layout& layout);

    void RenderMemory(Layout& layout);
    void RenderSystem(Layout& layout);

    void RenderSectionHeader(Layout& layout, const char* title);

    void RenderMemoryUsage(Layout& layout, const char* title, const MemoryInfo& memory);
};
