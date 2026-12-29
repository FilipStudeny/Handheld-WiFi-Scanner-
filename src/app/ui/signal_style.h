#pragma once

#include "constants.h"
#include "utils/Networking/signal_strength.h"

#pragma region Helpers

namespace UI {

    // Choose a color based on signal quality
    inline uint16_t SignalColor(int32_t rssiDbm) {
        return rssiDbm >= SignalStrength::GOOD_DBM   ? Colors::GREEN
               : rssiDbm >= SignalStrength::FAIR_DBM ? Colors::FAIR_SIGNAL_COLOR
                                                     : Colors::RED;
    }
}

#pragma endregion Helpers
