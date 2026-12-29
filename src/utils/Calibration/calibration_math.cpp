#include "utils/Calibration/calibration_math.h"
#include <math.h>
#include <algorithm>

#pragma region Affine Calibration

// Calculate the transform from raw touch to screen space
bool CalibrationMath::SolveAffineTransform(const RawPoint* calibrationSamples,
                                           const Point* calibrationTargets, int sampleCount,
                                           uint32_t formatMagic, CalibrationData& output) {
    if (!calibrationSamples || !calibrationTargets || sampleCount < 3) {
        return false;
    }

    float augmentedMatrix[3][5] = {};

    for (int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex) {
        const float rawCoordinates[] = {calibrationSamples[sampleIndex].x, calibrationSamples[sampleIndex].y,
                                        1.0f};

        for (int row = 0; row < 3; ++row) {

            for (int column = 0; column < 3; ++column) {
                augmentedMatrix[row][column] += rawCoordinates[row] * rawCoordinates[column];
            }

            augmentedMatrix[row][3] += rawCoordinates[row] * calibrationTargets[sampleIndex].x;

            augmentedMatrix[row][4] += rawCoordinates[row] * calibrationTargets[sampleIndex].y;
        }
    }

    for (int pivotColumn = 0; pivotColumn < 3; ++pivotColumn) {
        int pivotRow = pivotColumn;

        for (int candidateRow = pivotColumn + 1; candidateRow < 3; ++candidateRow) {
            if (fabsf(augmentedMatrix[candidateRow][pivotColumn]) >
                fabsf(augmentedMatrix[pivotRow][pivotColumn])) {
                pivotRow = candidateRow;
            }
        }

        if (fabsf(augmentedMatrix[pivotRow][pivotColumn]) < 0.00001f) {
            return false;
        }

        if (pivotRow != pivotColumn) {
            for (int column = 0; column < 5; ++column) {
                std::swap(augmentedMatrix[pivotColumn][column], augmentedMatrix[pivotRow][column]);
            }
        }

        const float pivotValue = augmentedMatrix[pivotColumn][pivotColumn];

        for (int column = pivotColumn; column < 5; ++column) {
            augmentedMatrix[pivotColumn][column] /= pivotValue;
        }

        for (int row = 0; row < 3; ++row) {
            if (row == pivotColumn) {
                continue;
            }

            const float eliminationFactor = augmentedMatrix[row][pivotColumn];

            for (int column = pivotColumn; column < 5; ++column) {
                augmentedMatrix[row][column] -= eliminationFactor * augmentedMatrix[pivotColumn][column];
            }
        }
    }

    output = {augmentedMatrix[0][3],
              augmentedMatrix[1][3],
              augmentedMatrix[2][3],

              augmentedMatrix[0][4],
              augmentedMatrix[1][4],
              augmentedMatrix[2][4],

              formatMagic};

    return true;
}

#pragma endregion Affine Calibration
