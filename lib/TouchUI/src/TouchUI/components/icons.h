#pragma once

#include <stdint.h>
#include "TouchUI/core/types.h"

#pragma region Rendering

// Bitmap icon drawing interface
namespace UI {

    void DrawIcon(Icon icon, const Point& position, int pixelSize, uint16_t color);
}

#pragma endregion Rendering
