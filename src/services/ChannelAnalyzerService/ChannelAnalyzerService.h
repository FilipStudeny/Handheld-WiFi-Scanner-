#pragma once

#include "types.h"

#include "services/WifiService/WifiService.h"

// Calculates channel usage from scanned access points
class ChannelAnalyzerService {
public:
    using Band = WifiBand;

    using Channel = WifiChannelSummary;

    explicit ChannelAnalyzerService(WifiService& wifiService) : wifiService(wifiService) {}

    bool ScanChannels() { return wifiService.ScanAccessPointsForDiagnostics(); }

    void CancelChannelScan() {
        wifiService.CancelDiagnosticAccessPointScan();
    }
    ScanState GetScanState() const { return wifiService.GetDiagnosticScanState(); }
    uint32_t GetChannelScanResultsChangeCount() const { return wifiService.GetDiagnosticScanResultsChangeCount(); }

    int GetDiscoveredNetworkCount() const { return wifiService.GetDiagnosticDiscoveredAccessPointCount(); }

    int GetReadableNetworkCount() const { return static_cast<int>(wifiService.GetDiagnosticAccessPoints().size()); }
    int GetAccessPointCount(Band band) const;

    const WifiEntry* GetAccessPoint(Band band, int index) const;
    Channel GetChannelStatistics(int channel) const;

    static bool IsChannelInBand(int channel, Band band);
    static int GetChannelGroupCount(Band band);
    static int GetChannelsInGroup(Band band, int rangeIndex, int (&outputChannels)[14]);

private:
    WifiService& wifiService;
};
