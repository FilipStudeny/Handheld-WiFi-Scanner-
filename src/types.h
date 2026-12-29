#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <functional>
#include "constants.h"
#include "domain/networking.h"
#include "domain/calibration.h"
#include "TouchUI/core/geometry.h"
#include "domain/pages.h"
#include "TouchUI/core/types.h"
#include "domain/wifi.h"

namespace UI {
    class Layout;
    class Keyboard;
    class ScrollList;
}
using UI::Point;
using UI::Rect;
using UI::Layout;
using UI::Keyboard;
using UI::ScrollList;
using RawPoint = UI::Point2D<float>;

// Start and end positions of a tap or swipe
struct TouchGesture {
    Point start;
    Point end;
    bool swipe;
};
