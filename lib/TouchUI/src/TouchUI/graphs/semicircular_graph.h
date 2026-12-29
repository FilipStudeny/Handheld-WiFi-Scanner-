#pragma once

#include "TouchUI/core/types.h"

#pragma region Rendering

// Semicircular gauge rendering interface
namespace UI {
    void DrawSemicircularGraph(const Rect& area, GraphRange range, int64_t value, bool valid,
                               const SemicircularGraphStyle& style = SemicircularGraphStyle{});
}

#pragma endregion Rendering
