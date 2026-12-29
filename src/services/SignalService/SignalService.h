#pragma once

#include "utils/Containers/rolling_history.h"
#include "types.h"

#include <Arduino.h>
#include <stddef.h>

// Samples WiFi signal strength over time
class SignalService {
public:
    enum : size_t { CAPACITY = NetworkConfig::SIGNAL_HISTORY_CAPACITY };
    enum : uint32_t { INTERVAL_MS = NetworkConfig::SIGNAL_SAMPLE_MS };

    using Sample = SignalSample;

    using Statistics = SignalStatistics;

    void StartSignalSampling(uint32_t nowMs, bool connected, const String& ssid, int32_t rssi);
    void PauseSignalSampling() {
        isSampling = false;
    }
    void ClearSignalHistory();
    void StopSamplingAndClearHistory();

    bool SampleSignalIfDue(uint32_t nowMs, bool connected, const String& ssid, int32_t rssi);

    bool IsSampling() const { return isSampling; }
    size_t GetSampleCount() const { return signalHistory.Count(); }
    uint32_t GetSignalHistoryChangeCount() const { return signalHistoryChangeCount; }
    const String& GetSampledSSID() const { return sampledSSID; }
    Sample GetSample(size_t sampleIndex) const;
    Statistics GetStatistics() const;

private:
    RollingHistory<Sample, CAPACITY> signalHistory;
    uint32_t lastSampleAtMs = 0;
    uint32_t signalHistoryChangeCount = 0;
    bool isSampling = false;

    bool hasSampledNetwork = false;
    String sampledSSID;
};
