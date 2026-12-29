#pragma once

#include "TouchUI/core/types.h"

#pragma region Rendering

// Bar graph rendering interface
namespace UI {
    void DrawBarGraph(const Rect& plot, const BarGraphItem* items, size_t graphBarCount, int64_t maximum,
                      const BarGraphStyle& style = BarGraphStyle{});
}

#pragma endregion Rendering
