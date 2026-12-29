#pragma once

#include "TouchUI/core/types.h"

#pragma region Rendering

// Line graph rendering interface
namespace UI {
    void DrawLineGraph(const Rect& plot, GraphRange range, const LineGraphPoint* points, size_t graphPointCount,
                       size_t graphSlotCount, const int64_t* ticks, size_t tickCount,
                       const LineGraphStyle& style = LineGraphStyle{});
}

#pragma endregion Rendering
