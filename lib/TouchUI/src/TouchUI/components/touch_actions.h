#pragma once

#include "TouchUI/core/types.h"

#include <functional>
#include <utility>
#include <vector>

namespace UI {

    class ActionList;

    class TapBinding {
    public:
        TapBinding() = default;

        void Register(const Rect& bounds) const;

    private:
        friend class ActionList;
        TapBinding(ActionList& owner, Action action) : owner(&owner), action(std::move(action)) {}

        ActionList* owner = nullptr;
        Action action;
    };

    // Stores touch regions and their callbacks
    class ActionList {
    public:
        void Clear();
        void Add(const Rect& bounds, Action onTap);
        bool HandleTap(const Point& point);

        TapBinding Bind(Action onTap) { return TapBinding(*this, std::move(onTap)); }

    private:
        struct Entry {
            Rect bounds;
            Action onTap;
        };

        std::vector<Entry> entries;
    };

}
