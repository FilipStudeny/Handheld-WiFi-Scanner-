#include "app/ui/target_input/target_input_actions.h"
#include "app/navigation/navigation.h"

// Forward keyboard input and refresh the page
bool TargetInputActions::HandleTap(Navigation& navigation, TargetInput& input, const Point& point,
                                   String& target, const char* emptyMessage, const UI::Action& onSubmit) {
    const auto result = input.HandleTap(point, target, emptyMessage);
    if (result == TargetInput::Result::Ignored) {
        return false;
    }
    if (result == TargetInput::Result::Submitted && onSubmit) {
        onSubmit();
    }
    navigation.Refresh();
    return true;
}

bool TargetInputActions::Cancel(Navigation& navigation, TargetInput& input) {
    if (!input.Cancel()) {
        return false;
    }
    navigation.Refresh();
    return true;
}
