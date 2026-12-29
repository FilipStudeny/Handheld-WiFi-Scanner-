#include "TouchUI/components/touch_actions.h"

#pragma region Touch Actions

void UI::TapBinding::Register(const Rect& bounds) const {
    if (owner && action) {
        owner->Add(bounds, action);
    }
}

void UI::ActionList::Clear() {
    entries.clear();
}

void UI::ActionList::Add(const Rect& bounds, Action onTap) {
    if (onTap && bounds.w > 0 && bounds.h > 0) {
        entries.push_back({bounds, std::move(onTap)});
    }
}

// Run the callback for the tapped area
bool UI::ActionList::HandleTap(const Point& point) {
    for (auto entryIterator = entries.rbegin(); entryIterator != entries.rend(); ++entryIterator) {
        if (!entryIterator->bounds.hit(point)) {
            continue;
        }

        Action action = entryIterator->onTap;
        action();
        return true;
    }
    return false;
}

#pragma endregion Touch Actions
