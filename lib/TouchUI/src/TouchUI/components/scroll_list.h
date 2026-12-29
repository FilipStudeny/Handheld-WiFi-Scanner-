#pragma once

#include <functional>
#include "TouchUI/core/types.h"

namespace UI {
class Layout;

// Shared scrolling and viewport logic
class ScrollList {
public:
    using RowRenderer = std::function<void(const Rect&, int)>;

    static constexpr int ContentRightInset() { return SCROLLBAR_WIDTH + 3; }

    explicit ScrollList(int rowHeight) : rowHeight(rowHeight > 0 ? rowHeight : 1) {}

    void SetItems(const Rect& bounds, int totalItemCount);

    void Render(const Rect& bounds, int totalItemCount, const RowRenderer& renderRow,
                const String& emptyText = String());

    bool ScheduleRender(Layout& layout, int height, int itemCount, const String& contentCacheKey,
               RowRenderer renderRow, bool followEnd = false,
               const String& emptyText = String());

    bool Scroll(int scrollRowCount);
    bool IsAtEnd() const { return firstVisibleIndex == MaxFirstVisibleIndex(); }
    void ScrollToEnd() {
        firstVisibleIndex = MaxFirstVisibleIndex();
    }

    bool HandleSwipe(const Point& start, const Point& end);

    int FindItemAt(const Point& point) const;

    void Reset();

    int FirstVisibleIndex() const { return firstVisibleIndex; }

    int VisibleCount() const;

protected:
    using RowScheduler = std::function<void(const Rect&, int)>;
    bool ScheduleViewport(Layout& layout, int height, int itemCount, bool followEnd,
                          const String& emptyText, const RowScheduler& scheduleRow);

private:
    Rect bounds{};

    const int rowHeight;

    int totalItemCount = 0;
    int firstVisibleIndex = 0;

    static constexpr int SCROLLBAR_WIDTH = 5;

    int MaxFirstVisibleIndex() const;
};

}
