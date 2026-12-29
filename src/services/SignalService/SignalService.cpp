#include "services/SignalService/SignalService.h"

#pragma region Lifecycle

void SignalService::StartSignalSampling(uint32_t nowMs, bool connected, const String& ssid, int32_t rssi) {
    isSampling = true;
    SampleSignalIfDue(nowMs, connected, ssid, rssi);
}

void SignalService::StopSamplingAndClearHistory() {
    isSampling = false;
    ClearSignalHistory();
}

void SignalService::ClearSignalHistory() {
    signalHistory.Clear();
    lastSampleAtMs = 0;
    hasSampledNetwork = false;
    sampledSSID = String();
    ++signalHistoryChangeCount;
}

#pragma endregion Lifecycle

#pragma region Update

// Sample at the configured interval
bool SignalService::SampleSignalIfDue(uint32_t nowMs, bool connected, const String& ssid, int32_t rssi) {
    if (!isSampling) {
        return false;
    }

    if (connected && (!hasSampledNetwork || sampledSSID != ssid)) {
        ClearSignalHistory();
        sampledSSID = ssid;
        hasSampledNetwork = true;
    }

    if (signalHistory.Count() != 0) {
        const uint32_t elapsed = nowMs - lastSampleAtMs;
        const uint32_t elapsedIntervals = elapsed / INTERVAL_MS;

        if (!elapsedIntervals) {
            return false;
        }

        const size_t missingSampleCount = elapsedIntervals > CAPACITY ? CAPACITY - 1 : elapsedIntervals - 1;
        for (size_t sampleIndex = 0; sampleIndex < missingSampleCount; ++sampleIndex) {
            signalHistory.Append({0, false});
        }

        lastSampleAtMs += elapsedIntervals * INTERVAL_MS;
    } else {
        lastSampleAtMs = nowMs;
    }

    const bool valid = connected && rssi >= -127 && rssi < 0;
    signalHistory.Append({valid ? static_cast<int16_t>(rssi) : int16_t(0), valid});
    ++signalHistoryChangeCount;
    return true;
}

#pragma endregion Update

#pragma region Statistics

SignalService::Sample SignalService::GetSample(size_t sampleIndex) const {
    if (sampleIndex >= signalHistory.Count()) {
        return {0, false};
    }
    return signalHistory.At(sampleIndex);
}

// Calculate statistics from the recorded samples
SignalService::Statistics SignalService::GetStatistics() const {
    Statistics signalStatistics;
    for (size_t sampleIndex = 0; sampleIndex < signalHistory.Count(); ++sampleIndex) {
        const auto sample = GetSample(sampleIndex);
        if (!sample.valid) {
            continue;
        }

        if (!signalStatistics.validSampleCount || sample.dbm < signalStatistics.minimumRssiDbm) {
            signalStatistics.minimumRssiDbm = sample.dbm;
        }
        if (!signalStatistics.validSampleCount || sample.dbm > signalStatistics.maximumRssiDbm) {
            signalStatistics.maximumRssiDbm = sample.dbm;
        }
        signalStatistics.totalRssiDbm += sample.dbm;
        ++signalStatistics.validSampleCount;
    }
    return signalStatistics;
}

#pragma endregion Statistics
