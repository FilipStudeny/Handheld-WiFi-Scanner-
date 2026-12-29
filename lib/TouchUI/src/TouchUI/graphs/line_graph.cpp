#include "TouchUI/detail/text.h"

#include "TouchUI/graphs/line_graph.h"
#include "TouchUI/detail/graph_math.h"
#include "TouchUI/renderer/display.h"
#include "TouchUI/renderer/ui.h"
#include <cstdio>

#pragma region Rendering

// Map samples to the plot and connect valid points
void UI::DrawLineGraph(const Rect& plot, GraphRange range, const LineGraphPoint* points, size_t graphPointCount,
                       size_t graphSlotCount, const int64_t* ticks, size_t tickCount, const LineGraphStyle& style) {
    if (plot.w <= 0 || plot.h <= 0 || !graphSlotCount || !GraphMath::ValidRange(range)) {
        return;
    }
    const int bottom = plot.y + plot.h - 1;
    const auto mapY = [&](int64_t value) {
        return plot.y + static_cast<int>((1.0 - GraphMath::Fraction(value, range)) * (plot.h - 1));
    };

    const auto mapX = [&](size_t slot) {
        return plot.x + (graphSlotCount == 1
                             ? plot.w - 1
                             : static_cast<int>(static_cast<double>(slot) * (plot.w - 1) / (graphSlotCount - 1)));
    };

    for (size_t pointIndex = 0; ticks && pointIndex < tickCount; ++pointIndex) {
        if (ticks[pointIndex] < range.minimum || ticks[pointIndex] > range.maximum) {
            continue;
        }
        const int y = mapY(ticks[pointIndex]);
        UI::Display().drawFastHLine(plot.x, y, plot.w, style.gridColor);
        if (style.axisLabelWidth > 0) {
            char number[24];
            snprintf(number, sizeof(number), Text::FORMAT_GRAPH_VALUE,
                     static_cast<long long>(ticks[pointIndex]));
            UI::label(UI::FitText(String(number), style.axisLabelWidth, 1), plot.x - style.axisLabelWidth,
                      y - style.tickLabelOffsetY, style.labelColor, 1);
        }
    }
    if (style.verticalGridStep) {
        for (size_t slot = style.verticalGridStep - 1; slot < graphSlotCount;) {
            UI::Display().drawFastVLine(mapX(slot), plot.y, plot.h, style.gridColor);
            if (graphSlotCount - slot <= style.verticalGridStep) {
                break;
            }
            slot += style.verticalGridStep;
        }
    }

    if (!points) {
        return;
    }
    if (graphPointCount > graphSlotCount) {
        points += graphPointCount - graphSlotCount;
        graphPointCount = graphSlotCount;
    }
    bool previousValid = false;
    int previousX = 0;
    int previousY = 0;
    for (size_t pointIndex = 0; pointIndex < graphPointCount; ++pointIndex) {
        const auto& point = points[pointIndex];
        const int x = mapX(graphSlotCount - graphPointCount + pointIndex);
        if (!point.valid) {
            if (style.gapMarkerHeight > 0) {
                UI::Display().drawFastVLine(x, bottom + style.gapMarkerOffset, style.gapMarkerHeight, style.gapColor);
            }
            previousValid = false;
            continue;
        }
        const int y = mapY(point.value);
        if (previousValid) {
            UI::Display().drawLine(previousX, previousY, x, y, point.color);
        }
        UI::Display().drawPixel(x, y, point.color);
        previousValid = true;
        previousX = x;
        previousY = y;
    }
}

#pragma endregion Rendering
