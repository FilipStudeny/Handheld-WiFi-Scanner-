#include "TouchUI/detail/text.h"

#include "TouchUI/graphs/bar_graph.h"
#include "TouchUI/detail/graph_math.h"
#include "TouchUI/renderer/display.h"
#include "TouchUI/renderer/ui.h"
#include <algorithm>
#include <cstdio>

#pragma region Rendering

// Scale and draw values as bars
void UI::DrawBarGraph(const Rect& plot, const BarGraphItem* items, size_t graphBarCount, int64_t maximum,
                      const BarGraphStyle& style) {
    if (!items || !graphBarCount || plot.w <= 0 || plot.h < 2 || maximum <= 0 ||
        graphBarCount > static_cast<size_t>(plot.w)) {
        return;
    }
    const int bottom = plot.y + plot.h - 1;
    const int step = plot.w / static_cast<int>(graphBarCount);
    const int gap = std::max(0, std::min(style.barGap, step - 1));
    UI::Display().drawFastHLine(plot.x, bottom, plot.w, style.axisColor);
    for (size_t barIndex = 0; barIndex < graphBarCount; ++barIndex) {
        const auto& item = items[barIndex];
        const int x = plot.x + static_cast<int>(barIndex) * step;
        const int height =
            item.value > 0
                ? std::max(1, static_cast<int>(GraphMath::Fraction(item.value, {0, maximum}) * (plot.h - 1)))
                : 0;
        if (height) {
            UI::Display().fillRect(x + gap / 2, bottom - height, step - gap, height, item.color);
        }
        const Rect column{x, plot.y, step, plot.h};
        if (style.showValues) {
            char number[24];
            snprintf(number, sizeof(number), Text::FORMAT_GRAPH_VALUE,
                     static_cast<long long>(item.value));
            UI::CenterLabel(column, String(number), bottom - height - 9, style.valueColor);
        }
        if (style.showLabels) {
            UI::CenterLabel(column, item.label, bottom + 3, style.labelColor);
        }
    }
}

#pragma endregion Rendering
