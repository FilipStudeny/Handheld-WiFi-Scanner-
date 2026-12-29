#pragma once

#include "constants.h"
#include <stdint.h>

#pragma region Helpers

namespace SignalStrength {
    // Convert RSSI into a signal quality label
    inline const char* Quality(int32_t rssiDbm) {
        if (rssiDbm >= EXCELLENT_DBM) { return Messages::Signal::MSG_EXCELLENT; }
        if (rssiDbm >= GOOD_DBM) { return Messages::Signal::MSG_GOOD; }
        if (rssiDbm >= FAIR_DBM) { return Messages::Common::MSG_FAIR; }
        return Messages::Common::MSG_WEAK;
    }

    inline int Bars(int32_t rssiDbm) { return rssiDbm >= FOUR_BARS_DBM ? 4 : rssiDbm >= GOOD_DBM ? 3 : rssiDbm >= FAIR_DBM ? 2 : 1; }
}

#pragma endregion Helpers
