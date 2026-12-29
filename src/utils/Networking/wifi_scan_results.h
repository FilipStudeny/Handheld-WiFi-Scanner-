#pragma once

#include "domain/wifi.h"
#include <algorithm>
#include <vector>

namespace WifiScanResults {
    inline bool HasStrongerSignal(const WifiEntry& firstNetwork, const WifiEntry& secondNetwork) {
        return firstNetwork.rssi > secondNetwork.rssi;
    }

    inline void SortBySignalStrength(std::vector<WifiEntry>& networks) {
        std::sort(networks.begin(), networks.end(), HasStrongerSignal);
    }

    // Limit results to the strongest networks
    inline void KeepStrongestNetworks(std::vector<WifiEntry>& networks, size_t maximumNetworkCount) {
        SortBySignalStrength(networks);
        if (networks.size() > maximumNetworkCount) {
            networks.resize(maximumNetworkCount);
        }
    }

    inline const WifiEntry* FindAccessPointByBssid(const std::vector<WifiEntry>& networks, const String& bssid) {
        const auto matchingNetwork = std::find_if(networks.begin(), networks.end(),
            [&bssid](const WifiEntry& network) { return network.bssid == bssid; });
        return matchingNetwork == networks.end() ? nullptr : &*matchingNetwork;
    }
}
