#pragma once

#include "app/ui/target_input/target_input.h"

class Navigation;

// Connect target input to page navigation
namespace TargetInputActions {
    bool HandleTap(Navigation& navigation, TargetInput& input, const Point& point,
                   String& target, const char* emptyMessage, const UI::Action& onSubmit = {});
    bool Cancel(Navigation& navigation, TargetInput& input);
}
