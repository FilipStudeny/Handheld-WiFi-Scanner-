#pragma once

#include <stdint.h>

#include "types.h"

// Detects taps and swipes from the touch controller
class TouchInput {
public:
    bool ReadTouchGesture(TouchGesture& gesture);

    bool IsActive() const;

    void Reset();

private:
    static constexpr uint32_t POLL_INTERVAL_MS = 12;
    static constexpr uint32_t RELEASE_DELAY_MS = 60;
    static constexpr uint32_t MIN_TAP_DURATION_MS = 20;

    static constexpr int MAX_TAP_MOVEMENT_PX = 18;

    bool isTrackingTouch = false;
    bool waitingForRelease = false;

    uint32_t touchStartedAtMs = 0;
    uint32_t lastContactAtMs = 0;
    uint32_t lastTouchReadAtMs = 0;

    Point startPosition{};
    Point endPosition{};

    int maximumMovementPx = 0;

    void TrackTouchPosition(const Point& position, uint32_t nowMs);

    bool IsValidTap() const;
    bool IsValidSwipe() const;
};
