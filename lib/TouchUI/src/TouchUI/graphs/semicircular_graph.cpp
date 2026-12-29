#include "TouchUI/graphs/semicircular_graph.h"
#include "TouchUI/detail/graph_math.h"
#include "TouchUI/renderer/display.h"
#include <algorithm>
#include <cmath>

#pragma region Rendering

// Draw the gauge and current value
void UI::DrawSemicircularGraph(const Rect& a, GraphRange range, int64_t value, bool valid,
                               const SemicircularGraphStyle& style) {
    if (a.w < 3 || a.h < 2 || style.segments <= 0 || style.thickness <= 0 || !GraphMath::ValidRange(range)) {
        return;
    }
    constexpr float PI_F = 3.14159265358979323846f;
    const int cx = a.x + a.w / 2;
    const int cy = a.y + a.h - 1;
    const int outer = std::min((a.w - 1) / 2, a.h - 1);
    const int inner = std::max(0, outer - style.thickness);
    const int lit =
        valid ? static_cast<int>(std::lround(GraphMath::Fraction(value, range) * style.segments)) : 0;
    const auto point = [&](float angle, int radius) -> Point {
        return {cx + static_cast<int>(std::lround(radius * std::cos(angle))),
                cy - static_cast<int>(std::lround(radius * std::sin(angle)))};
    };
    for (int segmentIndex = 0; segmentIndex < style.segments; ++segmentIndex) {
        const float start = PI_F * (1.0f - (segmentIndex + 0.13f) / style.segments);
        const float end = PI_F * (1.0f - (segmentIndex + 0.87f) / style.segments);
        const Point p0 = point(start, outer), p1 = point(end, outer);
        const Point p2 = point(end, inner), p3 = point(start, inner);
        uint16_t color = style.inactiveColor;
        if (segmentIndex < lit) {
            color = style.activeColor;
            const double segmentValue =
                static_cast<double>(range.minimum) +
                (static_cast<double>(range.maximum) - static_cast<double>(range.minimum)) * (segmentIndex + 0.5) /
                    style.segments;
            for (size_t b = 0; style.bands && b < style.bandCount; ++b) {
                if (segmentValue >= static_cast<double>(style.bands[b].minimum)) {
                    color = style.bands[b].color;
                }
            }
        }
        UI::Display().fillTriangle(p0.x, p0.y, p1.x, p1.y, p2.x, p2.y, color);
        UI::Display().fillTriangle(p0.x, p0.y, p2.x, p2.y, p3.x, p3.y, color);
    }
}

#pragma endregion Rendering
