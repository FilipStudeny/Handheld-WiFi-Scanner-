#include "services/ChannelAnalyzerService/ChannelAnalyzerService.h"

#pragma region Band Filtering

bool ChannelAnalyzerService::IsChannelInBand(int channel, Band band) {

    return band == Band::GHz24 ? channel >= 1 && channel <= 14 : channel > 14;
}

int ChannelAnalyzerService::GetAccessPointCount(Band band) const {
    int matchingAccessPointCount = 0;
    for (const auto& accessPoint : wifiService.GetDiagnosticAccessPoints()) {
        if (IsChannelInBand(accessPoint.channel, band)) {
            ++matchingAccessPointCount;
        }
    }
    return matchingAccessPointCount;
}

const WifiEntry* ChannelAnalyzerService::GetAccessPoint(Band band, int index) const {
    if (index < 0) {
        return nullptr;
    }
    for (const auto& accessPoint : wifiService.GetDiagnosticAccessPoints()) {
        if (IsChannelInBand(accessPoint.channel, band) && index-- == 0) {
            return &accessPoint;
        }
    }
    return nullptr;
}

#pragma endregion Band Filtering

#pragma region Channel Statistics

// Summarize access points on a channel
ChannelAnalyzerService::Channel ChannelAnalyzerService::GetChannelStatistics(int channel) const {
    Channel result;
    result.channelNumber = channel;
    for (const auto& accessPoint : wifiService.GetDiagnosticAccessPoints()) {
        if (accessPoint.channel != channel) {
            continue;
        }
        if (!result.accessPointCount || accessPoint.rssi > result.strongestRssiDbm) {
            result.strongestRssiDbm = accessPoint.rssi;
        }
        ++result.accessPointCount;
    }
    return result;
}

#pragma endregion Channel Statistics

#pragma region Channel Groups

int ChannelAnalyzerService::GetChannelGroupCount(Band band) {
    return band == Band::GHz24 ? 1 : 3;
}

// Return the channels in the selected range
int ChannelAnalyzerService::GetChannelsInGroup(Band band, int rangeIndex, int (&outputChannels)[14]) {
    if (band == Band::GHz24) {
        for (int channelIndex = 0; channelIndex < 14; ++channelIndex) {

            outputChannels[channelIndex] = channelIndex + 1;
        }
        return 14;
    }
    int firstChannel;
    int lastChannel;
    switch (rangeIndex) {
        case 0:
            firstChannel = 36;
            lastChannel = 64;
            break;
        case 1:
            firstChannel = 100;
            lastChannel = 144;
            break;
        case 2:
            firstChannel = 149;
            lastChannel = 177;
            break;
        default:
            return 0;
    }
    int channelCount = 0;
    for (int channelNumber = firstChannel; channelNumber <= lastChannel; channelNumber += 4) {
        outputChannels[channelCount++] = channelNumber;
    }
    return channelCount;
}

#pragma endregion Channel Groups
