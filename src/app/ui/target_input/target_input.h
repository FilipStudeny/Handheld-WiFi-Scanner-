#pragma once

#include "types.h"
#include "TouchUI/components/keyboard.h"

// Reusable keyboard input for network targets
class TargetInput {
public:
    enum class Result { Ignored, Changed, Submitted };
    void Open();
    void Reset();
    bool IsOpen() const { return isOpen; }
    bool Cancel();
    void Render(Layout& layout, const String& title);
    Result HandleTap(const Point& point, String& target, const char* emptyMessage);

private:
    Keyboard keyboard;
    String errorMessage;
    bool isOpen = false;
};
