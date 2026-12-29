#include "app/ui/target_input/target_input.h"

#pragma region Actions

void TargetInput::Reset() {
    keyboard.Reset(false, 253);
    errorMessage = "";
    isOpen = false;
}

void TargetInput::Open() {
    Reset();
    isOpen = true;
}

bool TargetInput::Cancel() {
    if (!isOpen) {
        return false;
    }
    Reset();
    return true;
}

#pragma endregion Actions

#pragma region Rendering

void TargetInput::Render(Layout& layout, const String& title) {
    if (isOpen) {
        keyboard.Render(layout, title, errorMessage);
    }
}

#pragma endregion Rendering

#pragma region Input

TargetInput::Result TargetInput::HandleTap(const Point& point, String& target, const char* emptyMessage) {
    if (!isOpen) {
        return Result::Ignored;
    }
    const auto result = keyboard.HandleTap(point);
    if (result == Keyboard::Result::Ignored) {
        return Result::Ignored;
    }
    // Validate the entered target before submitting
    if (result == Keyboard::Result::Submit) {
        String enteredTarget = keyboard.GetText();
        enteredTarget.trim();
        if (!enteredTarget.length()) {
            errorMessage = emptyMessage;
            return Result::Changed;
        }
        target = enteredTarget;
        Reset();
        return Result::Submitted;
    }
    errorMessage = "";
    return Result::Changed;
}

#pragma endregion Input
