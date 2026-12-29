#include "pages/Calibration/calibration_page.h"
#include "hardware/Devices/Devices.h"
#include "constants.h"

#include <Preferences.h>
#include <math.h>
#include <algorithm>

#include "TouchUI/renderer/ui.h"
#include "utils/Calibration/calibration_math.h"

#pragma region Configuration

namespace {

    constexpr uint32_t CALIBRATION_MAGIC = 0xC5202602;

    constexpr const char* STORAGE_NAMESPACE = "touch-v2";
    constexpr const char* STORAGE_KEY = "cal";

    constexpr int CALIBRATION_POINT_COUNT = 4;

    constexpr int CALIBRATION_SAMPLE_COUNT = 8;

    constexpr int MIN_VALID_CALIBRATION_SAMPLES = 3;

    constexpr uint32_t RELEASE_DELAY_MS = 110;
    constexpr uint32_t SETTLE_DELAY_MS = 40;
    constexpr uint32_t SAMPLE_INTERVAL_MS = 10;

    constexpr Point calibrationTargets[CALIBRATION_POINT_COUNT] = {
        {30, 30}, {290, 30}, {30, 210}, {290, 210}};

}

#pragma endregion Configuration

#pragma region Calibration State

namespace {

    Preferences calibrationStorage;

    CalibrationMath::CalibrationData touchCalibration{};

    RawPoint calibrationSamples[CALIBRATION_POINT_COUNT]{};

}

#pragma endregion Calibration State

#pragma region Touch Sampling

namespace {

    void WaitForTouchRelease() {
        uint32_t releasedAt = 0;

        while (true) {
            if (touch.touched()) {
                releasedAt = 0;
            } else {
                if (!releasedAt) {
                    releasedAt = millis();
                }

                if (millis() - releasedAt >= RELEASE_DELAY_MS) {
                    return;
                }
            }

            delay(SAMPLE_INTERVAL_MS);
        }
    }

    // Average several samples to reduce touch noise
    RawPoint CaptureAverageRawTouch() {
        while (true) {
            WaitForTouchRelease();

            while (!touch.touched()) {
                delay(SAMPLE_INTERVAL_MS);
            }

            delay(SETTLE_DELAY_MS);

            RawPoint accumulatedCoordinates{};
            int validSampleCount = 0;

            for (int sampleIndex = 0; sampleIndex < CALIBRATION_SAMPLE_COUNT; ++sampleIndex) {
                if (touch.touched()) {
                    const TS_Point rawTouchPoint = touch.getPoint();

                    accumulatedCoordinates.x += rawTouchPoint.x;
                    accumulatedCoordinates.y += rawTouchPoint.y;

                    ++validSampleCount;
                }

                delay(SAMPLE_INTERVAL_MS);
            }

            WaitForTouchRelease();

            if (validSampleCount >= MIN_VALID_CALIBRATION_SAMPLES) {
                return {accumulatedCoordinates.x / validSampleCount,
                        accumulatedCoordinates.y / validSampleCount};
            }
        }
    }

}

#pragma endregion Touch Sampling

#pragma region Persistent Storage

namespace {

    // Check that stored calibration data is valid
    bool LoadSavedCalibration() {
        const size_t storedSize = calibrationStorage.getBytesLength(STORAGE_KEY);

        if (storedSize != sizeof(touchCalibration)) {
            return false;
        }

        calibrationStorage.getBytes(STORAGE_KEY, &touchCalibration, sizeof(touchCalibration));

        return touchCalibration.magic == CALIBRATION_MAGIC;
    }

    bool SaveCalibration() {
        const size_t writtenBytes =
            calibrationStorage.putBytes(STORAGE_KEY, &touchCalibration, sizeof(touchCalibration));

        return writtenBytes == sizeof(touchCalibration);
    }

}

#pragma endregion Persistent Storage

#pragma region Calibration Rendering

namespace {

    void RenderCalibrationTarget(int targetIndex) {
        const Point& targetPosition = calibrationTargets[targetIndex];

        tft.fillScreen(Colors::BG);

        UI::label(Messages::Calibration::MSG_TOUCH_THE_CROSSHAIR, 40, 83, Colors::WHITE, 2);

        UI::label(Messages::Calibration::MSG_POINT + String(targetIndex + 1) +
                      Messages::Common::SEPARATOR_SLASH + String(CALIBRATION_POINT_COUNT),
                  121, 110, Colors::MUTED);

        UI::crossed_button(targetPosition);
    }

    void RenderCalibrationError() {
        tft.fillScreen(Colors::BG);

        UI::label(Messages::Calibration::MSG_TRY_CALIBRATION_AGAIN, 15, 100, Colors::RED, 2);

        delay(900);
    }

    void RenderCalibrationResult(bool saved) {
        tft.fillScreen(Colors::BG);

        if (saved) {
            UI::label(Messages::Calibration::MSG_CALIBRATION_SAVED, 36, 105, Colors::GREEN, 2);
        } else {
            UI::label(Messages::Calibration::MSG_CALIBRATION_NOT_SAVED, 15, 105, Colors::RED, 2);
        }

        delay(650);
    }

}

#pragma endregion Calibration Rendering

#pragma region Calibration Procedure

namespace {

    // Collect samples at each calibration target
    void RunInteractiveCalibration() {
        while (true) {

            for (int targetIndex = 0; targetIndex < CALIBRATION_POINT_COUNT; ++targetIndex) {
                RenderCalibrationTarget(targetIndex);

                calibrationSamples[targetIndex] = CaptureAverageRawTouch();
            }

            if (CalibrationMath::SolveAffineTransform(calibrationSamples, calibrationTargets,
                                                      CALIBRATION_POINT_COUNT, CALIBRATION_MAGIC,
                                                      touchCalibration)) {
                break;
            }

            RenderCalibrationError();
        }

        const bool saved = SaveCalibration();

        RenderCalibrationResult(saved);
    }

}

#pragma endregion Calibration Procedure

#pragma region Public Interface

void Calibration::Initialize() {
    calibrationStorage.begin(STORAGE_NAMESPACE, false);

    if (!LoadSavedCalibration()) {
        RunInteractiveCalibration();
    }
}

void Calibration::Reset() {
    RunInteractiveCalibration();
}

// Convert raw touch coordinates to screen coordinates
Point Calibration::MapTouch(const TS_Point& rawTouchPoint) {
    const float screenX = touchCalibration.screenXFromRawX * rawTouchPoint.x +
                          touchCalibration.screenXFromRawY * rawTouchPoint.y + touchCalibration.screenXOffset;

    const float screenY = touchCalibration.screenYFromRawX * rawTouchPoint.x +
                          touchCalibration.screenYFromRawY * rawTouchPoint.y + touchCalibration.screenYOffset;

    return {constrain((int)roundf(screenX), 0, DisplayConfig::SW - 1),
            constrain((int)roundf(screenY), 0, DisplayConfig::SH - 1)};
}

#pragma endregion Public Interface
