#pragma once

#include <Arduino.h>
#include "TouchUI/core/types.h"

namespace UI {
class Layout;

// Touch keyboard with optional password masking
class Keyboard {
public:
    enum class Result { Ignored, Changed, Submit };

    void Reset(bool isPasswordInput = false, size_t maximumInputLength = 64);
    const String& GetText() const { return inputText; }
    void Render(Layout& layout, const String& title, const String& message);
    Result HandleTap(const Point& point);

private:
    enum class Mode { Letters, Numbers, Symbols };
    enum class Control { Mode, Case, Space, Delete, Submit };

    String inputText;

    bool isPasswordInput = false;

    bool isInputVisible = true;
    bool isUppercase = false;

    size_t maximumInputLength = 64;
    Mode keyboardMode = Mode::Letters;
    uint32_t keyboardInputChangeCount = 0;
    Rect keyboardBounds{};

    const char* GetRowCharacters(int row) const;
    char ApplyLetterCase(char key) const;
    Rect GetKeyBounds(int row, int column, int rowKeyCount) const;
    Rect GetControlBounds(Control control) const;
    Rect GetInputFieldBounds() const;

    Rect GetVisibilityButtonBounds() const;
    String FormatVisibleInput(int capacity) const;
    bool AppendCharacter(char key);
};

}
