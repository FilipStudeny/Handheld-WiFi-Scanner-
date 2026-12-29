#include "TouchUI/detail/text.h"

#include "TouchUI/components/keyboard.h"
#include "TouchUI/renderer/display.h"

#include <cstring>
#include "TouchUI/renderer/ui.h"
#include "TouchUI/components/layout.h"

namespace UI {
#pragma region Helpers

namespace {
    constexpr int HEIGHT = 192;
    constexpr int KEY_HEIGHT = 31;
    constexpr int KEY_GAP = 3;
    constexpr int KEY_TOP = 58;
    constexpr int KEY_STEP = KEY_HEIGHT + KEY_GAP;
    constexpr int CONTROL_TOP = KEY_TOP + 3 * KEY_STEP;
    constexpr int CONTROL_HEIGHT = HEIGHT - CONTROL_TOP;
    constexpr uint8_t FIELD_SIZE = 2;
    constexpr int VISIBILITY_BUTTON_WIDTH = 72;
    constexpr int FIELD_GAP = 4;

    const char* const LETTERS[] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
    const char* const NUMBERS[] = {"1234567890", "!@#$%^&*()", "-_=+[]{};:"};
    const char* const SYMBOLS[] = {"!@#$%^&*()", "-_=+[]{};:", "\"'`~\\|,.<>/?"};
}

#pragma endregion Helpers

#pragma region Lifecycle

void Keyboard::Reset(bool password, size_t limit) {
    inputText = String();
    isPasswordInput = password;
    isInputVisible = !isPasswordInput;
    isUppercase = false;
    maximumInputLength = limit;
    keyboardMode = Mode::Letters;
    keyboardBounds = {};
    ++keyboardInputChangeCount;
}

#pragma endregion Lifecycle

#pragma region Layout Calculations

const char* Keyboard::GetRowCharacters(int row) const {
    switch (keyboardMode) {
        case Mode::Numbers:
            return NUMBERS[row];
        case Mode::Symbols:
            return SYMBOLS[row];
        default:
            return LETTERS[row];
    }
}

char Keyboard::ApplyLetterCase(char key) const {
    return keyboardMode == Mode::Letters && isUppercase && key >= 'a' && key <= 'z'
               ? static_cast<char>(key - 'a' + 'A')
               : key;
}

Rect Keyboard::GetKeyBounds(int row, int column, int rowKeyCount) const {
    const int rowSlotCount = max(10, rowKeyCount);
    const int step = (keyboardBounds.w + KEY_GAP) / rowSlotCount;
    const int rowWidth = step * rowKeyCount - KEY_GAP;
    return {keyboardBounds.x + (keyboardBounds.w - rowWidth) / 2 + column * step,
            keyboardBounds.y + KEY_TOP + row * KEY_STEP, step - KEY_GAP, KEY_HEIGHT};
}

Rect Keyboard::GetControlBounds(Control control) const {
    const int weights[] = {17, 15, 25, 20, 23};
    const int availableControlWidth = keyboardBounds.w - 4 * KEY_GAP;
    const int selectedControlIndex = static_cast<int>(control);
    int precedingControlWeight = 0;
    for (int controlIndex = 0; controlIndex < selectedControlIndex; ++controlIndex) {
        precedingControlWeight += weights[controlIndex];
    }
    const int left = availableControlWidth * precedingControlWeight / 100;
    const int right = availableControlWidth * (precedingControlWeight + weights[selectedControlIndex]) / 100;
    return {keyboardBounds.x + left + selectedControlIndex * KEY_GAP, keyboardBounds.y + CONTROL_TOP, right - left,
            CONTROL_HEIGHT};
}

Rect Keyboard::GetInputFieldBounds() const {
    return {keyboardBounds.x, keyboardBounds.y + 14,
            keyboardBounds.w - (isPasswordInput ? VISIBILITY_BUTTON_WIDTH + FIELD_GAP : 0), 28};
}

Rect Keyboard::GetVisibilityButtonBounds() const {
    return {keyboardBounds.x + keyboardBounds.w - VISIBILITY_BUTTON_WIDTH, keyboardBounds.y + 14,
            VISIBILITY_BUTTON_WIDTH, 28};
}

// Fit the input text and hide passwords if needed
String Keyboard::FormatVisibleInput(int capacity) const {
    if (capacity <= 0) {
        return String();
    }
    const size_t inputLength = inputText.length();
    const bool overflow = inputLength > static_cast<size_t>(capacity);
    const size_t visibleCharacterCount = static_cast<size_t>(max(0, capacity - (overflow ? 3 : 0)));
    const size_t firstVisibleCharacterIndex = inputLength > visibleCharacterCount ? inputLength - visibleCharacterCount : 0;
    String visibleInputText = overflow ? Text::MSG_ELLIPSIS : "";
    for (size_t characterIndex = firstVisibleCharacterIndex; characterIndex < inputLength; ++characterIndex) {
        visibleInputText += isInputVisible ? inputText[characterIndex] : '*';
    }
    return visibleInputText;
}

#pragma endregion Layout Calculations

#pragma region Actions

bool Keyboard::AppendCharacter(char key) {
    if (inputText.length() >= maximumInputLength) {
        return false;
    }
    inputText += key;
    ++keyboardInputChangeCount;
    return true;
}

#pragma endregion Actions

#pragma region Rendering

// Build the keyboard and text field
void Keyboard::Render(Layout& layout, const String& title, const String& message) {
    if (!layout.Reserve(HEIGHT, keyboardBounds)) {
        keyboardBounds = {};
        return;
    }

    const Rect titleArea{keyboardBounds.x, keyboardBounds.y, keyboardBounds.w, 12};
    layout.Custom(titleArea, String("keyboard:title:") + title, [titleArea, title]() {
        UI::Display().fillRect(titleArea.x, titleArea.y, titleArea.w, titleArea.h, Colors::BG);
        UI::label(UI::FitText(title, titleArea.w, 1), titleArea.x, titleArea.y + 2, Colors::MUTED);
    });

    const Rect field = GetInputFieldBounds();

    layout.Custom(field, String("keyboard:field:") + String(keyboardInputChangeCount), [this, field]() {
        UI::Display().fillRect(field.x, field.y, field.w, field.h, Colors::BG);
        UI::Display().fillRoundRect(field.x, field.y, field.w, field.h, 4, Colors::PANEL);
        UI::Display().drawRoundRect(field.x, field.y, field.w, field.h, 4, Colors::Accent());
        const int capacity = (field.w - 12) / (6 * FIELD_SIZE);
        const int textY = field.y + (field.h - 8 * FIELD_SIZE) / 2;
        if (!inputText.length()) {
            UI::label(isPasswordInput ? Text::MSG_ENTER_PASSWORD
                                      : Text::MSG_ENTER_TEXT,
                      field.x + 5, textY, Colors::MUTED, FIELD_SIZE);
        } else {
            const String shown = FormatVisibleInput(capacity);
            UI::label(shown, field.x + 5, textY, Colors::WHITE, FIELD_SIZE);
            const int cursorX = field.x + 5 + shown.length() * 6 * FIELD_SIZE;
            UI::Display().drawFastVLine(cursorX, textY, 8 * FIELD_SIZE, Colors::WHITE);
        }
    });

    if (isPasswordInput) {
        const Rect visibility = GetVisibilityButtonBounds();
        layout.Custom(visibility, isInputVisible ? "keyboard:hide" : "keyboard:show", [this, visibility]() {
            UI::button(visibility,
                       isInputVisible ? Text::MSG_HIDE : Text::MSG_SHOW,
                       Colors::PANEL, 2, {}, isInputVisible ? UI::Icon::EyeOff : UI::Icon::Eye);
        });
    }

    const Rect status{keyboardBounds.x, keyboardBounds.y + 44, keyboardBounds.w, 12};
    const String statusText = message.length()
                                  ? message
                                  : String(String(inputText.length()) + "/" + String(maximumInputLength) +
                                           Text::MSG_CHARACTERS);
    layout.Custom(status, String("keyboard:status:") + (message.length() ? "error:" : "count:") + statusText,
                  [status, statusText, message]() {
                      UI::Display().fillRect(status.x, status.y, status.w, status.h, Colors::BG);
                      UI::label(UI::FitText(statusText, status.w, 1), status.x, status.y + 2,
                                message.length() ? Colors::RED : Colors::MUTED);
                  });

    const String modeKey = String(static_cast<int>(keyboardMode)) + ":" + String(isUppercase ? 1 : 0);
    const Rect keys{keyboardBounds.x, keyboardBounds.y + KEY_TOP, keyboardBounds.w, 3 * KEY_STEP - KEY_GAP};
    layout.Custom(keys, String("keyboard:keys:") + modeKey, [this, keys]() {
        UI::Display().fillRect(keys.x, keys.y, keys.w, keys.h, Colors::BG);
        for (int row = 0; row < 3; ++row) {
            const char* rowCharacters = GetRowCharacters(row);
            const int rowKeyCount = strlen(rowCharacters);
            for (int column = 0; column < rowKeyCount; ++column) {
                UI::button(GetKeyBounds(row, column, rowKeyCount), String(ApplyLetterCase(rowCharacters[column])),
                           Colors::PANEL, 2);
            }
        }
    });

    const Rect controls{keyboardBounds.x, keyboardBounds.y + CONTROL_TOP, keyboardBounds.w, CONTROL_HEIGHT};
    layout.Custom(
        controls, String("keyboard:controls:") + modeKey + (isPasswordInput ? ":secret" : ":text"),
        [this, controls]() {
            UI::Display().fillRect(controls.x, controls.y, controls.w, controls.h, Colors::BG);
            UI::button(GetControlBounds(Control::Mode),
                       keyboardMode == Mode::Letters   ? Text::MSG_KEY_NUMBERS
                       : keyboardMode == Mode::Numbers ? Text::MSG_KEY_SYMBOLS
                                                       : Text::MSG_KEY_UPPERCASE,
                       Colors::PANEL, 2);
            UI::button(GetControlBounds(Control::Case),
                       isUppercase ? Text::MSG_KEY_UPPERCASE
                                   : Text::MSG_KEY_LOWERCASE,
                       keyboardMode == Mode::Letters && isUppercase ? Colors::Accent() : Colors::PANEL, 2);
            UI::button(GetControlBounds(Control::Space), Text::MSG_SPACE, Colors::PANEL, 2);
            UI::button(GetControlBounds(Control::Delete), Text::MSG_DEL, Colors::PANEL, 2, {},
                       UI::Icon::Delete);
            UI::button(GetControlBounds(Control::Submit),
                       isPasswordInput ? Text::MSG_JOIN : Text::MSG_OK,
                       Colors::GREEN, 2, {}, UI::Icon::Check);
        });
}

#pragma endregion Rendering

#pragma region Input

// Handle character keys and keyboard controls
Keyboard::Result Keyboard::HandleTap(const Point& point) {
    if (!keyboardBounds.hit(point)) {
        return Result::Ignored;
    }
    if (isPasswordInput && GetVisibilityButtonBounds().hit(point)) {
        isInputVisible = !isInputVisible;
        ++keyboardInputChangeCount;
        return Result::Changed;
    }
    for (int row = 0; row < 3; ++row) {
        const char* rowCharacters = GetRowCharacters(row);
        const int rowKeyCount = strlen(rowCharacters);
        for (int column = 0; column < rowKeyCount; ++column) {
            if (GetKeyBounds(row, column, rowKeyCount).hit(point)) {
                return AppendCharacter(ApplyLetterCase(rowCharacters[column])) ? Result::Changed
                                                                               : Result::Ignored;
            }
        }
    }
    if (GetControlBounds(Control::Mode).hit(point)) {
        keyboardMode = keyboardMode == Mode::Letters   ? Mode::Numbers
                       : keyboardMode == Mode::Numbers ? Mode::Symbols
                                                       : Mode::Letters;
        return Result::Changed;
    }
    if (GetControlBounds(Control::Case).hit(point) && keyboardMode == Mode::Letters) {
        isUppercase = !isUppercase;
        return Result::Changed;
    }
    if (GetControlBounds(Control::Space).hit(point)) {
        return AppendCharacter(' ') ? Result::Changed : Result::Ignored;
    }
    if (GetControlBounds(Control::Delete).hit(point) && inputText.length()) {
        inputText.remove(inputText.length() - 1);
        ++keyboardInputChangeCount;
        return Result::Changed;
    }
    if (GetControlBounds(Control::Submit).hit(point)) {
        return Result::Submit;
    }
    return Result::Ignored;
}

#pragma endregion Input

}
