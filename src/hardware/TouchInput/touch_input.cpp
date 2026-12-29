#include "hardware/TouchInput/touch_input.h"
#include "hardware/Devices/Devices.h"

#include "pages/Calibration/calibration_page.h"

#pragma region Touch Tracking

bool TouchInput::IsActive() const {
    return isTrackingTouch || waitingForRelease;
}

void TouchInput::Reset() {
    isTrackingTouch = false;
    waitingForRelease = true;

    lastContactAtMs = lastTouchReadAtMs = millis();
}

// Track the start and movement of a touch
void TouchInput::TrackTouchPosition(const Point& position, uint32_t nowMs) {
    if (!isTrackingTouch) {
        isTrackingTouch = true;

        touchStartedAtMs = nowMs;
        startPosition = position;

        maximumMovementPx = 0;
    }

    const int movement = max(abs(position.x - startPosition.x), abs(position.y - startPosition.y));

    maximumMovementPx = max(maximumMovementPx, movement);

    endPosition = position;

    lastContactAtMs = nowMs;
}

bool TouchInput::IsValidTap() const {
    return lastContactAtMs - touchStartedAtMs >= MIN_TAP_DURATION_MS &&
           maximumMovementPx <= MAX_TAP_MOVEMENT_PX;
}

bool TouchInput::IsValidSwipe() const {
    const int horizontalMovement = abs(endPosition.x - startPosition.x);

    const int verticalMovement = abs(endPosition.y - startPosition.y);

    return lastContactAtMs - touchStartedAtMs >= MIN_TAP_DURATION_MS && verticalMovement >= 30 &&
           verticalMovement > horizontalMovement;
}

#pragma endregion Touch Tracking

#pragma region Polling

bool TouchInput::ReadTouchGesture(TouchGesture& gesture) {
    const uint32_t nowMs = millis();

    // Limit how often the touch controller is polled
    if (nowMs - lastTouchReadAtMs < POLL_INTERVAL_MS) {
        return false;
    }

    lastTouchReadAtMs = nowMs;

    if (touch.touched()) {
        if (waitingForRelease) {
            lastContactAtMs = nowMs;
        } else {
            TrackTouchPosition(Calibration::MapTouch(touch.getPoint()), nowMs);
        }

        return false;
    }

    if (nowMs - lastContactAtMs <= RELEASE_DELAY_MS) {
        return false;
    }

    if (waitingForRelease) {
        waitingForRelease = false;

        return false;
    }

    if (!isTrackingTouch) {
        return false;
    }

    isTrackingTouch = false;

    // Classify the completed gesture
    const bool swipe = IsValidSwipe();

    if (!swipe && !IsValidTap()) {
        return false;
    }

    gesture = TouchGesture{startPosition, endPosition, swipe};

    return true;
}

#pragma endregion Polling
