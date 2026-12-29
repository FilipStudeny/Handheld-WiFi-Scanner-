#pragma once

#include <stdint.h>
#include <stddef.h>

// Signal quality thresholds in dBm
namespace SignalStrength {
    constexpr int32_t GRAPH_MIN_DBM = -100;
    constexpr int32_t GRAPH_MAX_DBM = -30;
    constexpr int32_t EXCELLENT_DBM = -50;
    constexpr int32_t GOOD_DBM = -67;
    constexpr int32_t FAIR_DBM = -80;
    constexpr int32_t FOUR_BARS_DBM = -55;

}
