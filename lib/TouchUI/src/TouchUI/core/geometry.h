#pragma once

namespace UI {

// Coordinate type for raw and screen positions
template <typename T> struct Point2D {
    T x;
    T y;
};

using Point = Point2D<int>;

struct Rect {
    int x;
    int y;
    int w;
    int h;

    bool hit(const Point& point) const { return point.x >= x && point.x < x + w && point.y >= y && point.y < y + h; }
};

}
