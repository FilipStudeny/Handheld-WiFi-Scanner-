#pragma once

#include "TouchUI/core/types.h"
#include "TouchUI/components/scroll_list.h"

namespace UI {
    // Scrollable list with customizable item content
    class List : public ScrollList {
    public:
        using ItemProvider = std::function<ListItem(int)>;

        explicit List(int rowHeight, ListRowStyle style = ListRowStyle::Panel)
            : ScrollList(rowHeight), style(style) {}

        bool ScheduleItems(Layout& layout, int height, int listItemCount, ItemProvider provider, bool followEnd = false,
                        const String& emptyText = String());

        void RenderItems(const Rect& area, int listItemCount, const ItemProvider& provider,
                         const String& emptyText = String());

    private:
        ListRowStyle style;
        void DrawItem(const Rect& row, const ListItem& item) const;
    };
}
