#pragma once

#include "TouchUI/core/types.h"

#pragma region Helpers

namespace UI {
    // Helpers for scaling graph values
    namespace GraphMath {
        inline bool ValidRange(GraphRange range) { return range.maximum > range.minimum; }

        inline double Fraction(int64_t value, GraphRange range) {
            if (!ValidRange(range) || value <= range.minimum) { return 0.0; }
            if (value >= range.maximum) { return 1.0; }
            const uint64_t delta = static_cast<uint64_t>(value) - static_cast<uint64_t>(range.minimum);

            const uint64_t span = static_cast<uint64_t>(range.maximum) - static_cast<uint64_t>(range.minimum);
            return static_cast<double>(delta) / static_cast<double>(span);
        }
    }
}

#pragma endregion Helpers
