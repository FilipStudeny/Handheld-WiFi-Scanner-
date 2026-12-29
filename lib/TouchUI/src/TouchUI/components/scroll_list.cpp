#include "TouchUI/components/scroll_list.h"
#include "TouchUI/renderer/display.h"

#include "TouchUI/components/layout.h"

namespace UI {
#pragma region Calculations

int ScrollList::VisibleCount() const {
    return max(0, bounds.h / rowHeight);
}

int ScrollList::MaxFirstVisibleIndex() const {
    return max(0, totalItemCount - VisibleCount());
}

#pragma endregion Calculations

#pragma region Scrolling

void ScrollList::Reset() {
    firstVisibleIndex = 0;
    bounds = {};
    totalItemCount = 0;
}

// Clamp scrolling to the available item range
bool ScrollList::Scroll(int scrollRowCount) {
    const int newFirstVisibleIndex = max(0, min(MaxFirstVisibleIndex(), firstVisibleIndex + scrollRowCount));

    if (newFirstVisibleIndex == firstVisibleIndex) {
        return false;
    }

    firstVisibleIndex = newFirstVisibleIndex;

    return true;
}

bool ScrollList::HandleSwipe(const Point& start, const Point& end) {
    if (!bounds.hit(start)) {
        return false;
    }

    const int verticalDelta = start.y - end.y;

    if (!verticalDelta) {
        return false;
    }

    const int scrollRowCount = max(1, abs(verticalDelta) / rowHeight);

    return Scroll(verticalDelta > 0 ? scrollRowCount : -scrollRowCount);
}

#pragma endregion Scrolling

#pragma region Touch Input

int ScrollList::FindItemAt(const Point& point) const {
    if (!bounds.hit(point) || point.x >= bounds.x + bounds.w - ContentRightInset()) {
        return -1;
    }

    const int visibleRowIndex = (point.y - bounds.y) / rowHeight;

    const int actualItemIndex = firstVisibleIndex + visibleRowIndex;

    return visibleRowIndex < VisibleCount() && actualItemIndex < totalItemCount ? actualItemIndex : -1;
}

#pragma endregion Touch Input

#pragma region Rendering

void ScrollList::SetItems(const Rect& area, int itemCount) {
    bounds = area;
    totalItemCount = max(0, itemCount);
    firstVisibleIndex = min(firstVisibleIndex, MaxFirstVisibleIndex());
}

// Draw only the visible rows
void ScrollList::Render(const Rect& area, int itemCount, const RowRenderer& renderRow,
                        const String& emptyText) {
    SetItems(area, itemCount);

    if (bounds.w <= 0 || bounds.h <= 0) {
        return;
    }
    UI::Display().fillRect(bounds.x, bounds.y, bounds.w, bounds.h, Colors::BG);
    if (!totalItemCount) {
        if (emptyText.length() && bounds.w > 8 && bounds.h >= 12) {
            UI::label(UI::FitSingleLine(emptyText, bounds.w - 8), bounds.x + 4, bounds.y + 4, Colors::MUTED);
        }
        return;
    }
    if (bounds.w <= ContentRightInset() || bounds.h < rowHeight || rowHeight < 3) {
        return;
    }

    for (int visibleRowIndex = 0; visibleRowIndex < VisibleCount() && firstVisibleIndex + visibleRowIndex < totalItemCount; ++visibleRowIndex) {
        const Rect rowBounds{bounds.x, bounds.y + visibleRowIndex * rowHeight, bounds.w - ContentRightInset(),
                             rowHeight - 2};

        renderRow(rowBounds, firstVisibleIndex + visibleRowIndex);
    }

    if (totalItemCount > VisibleCount()) {
        const int x = bounds.x + bounds.w - SCROLLBAR_WIDTH;

        const int thumbHeight = min(bounds.h, max(8, bounds.h * VisibleCount() / totalItemCount));

        const int thumbY = bounds.y + (bounds.h - thumbHeight) * firstVisibleIndex / MaxFirstVisibleIndex();

        UI::Display().fillRect(x, bounds.y, SCROLLBAR_WIDTH, bounds.h, Colors::PANEL);

        UI::Display().fillRect(x, thumbY, SCROLLBAR_WIDTH, thumbHeight, Colors::Accent());
    }
}

bool ScrollList::ScheduleRender(Layout& layout, int height, int itemCount, const String& contentCacheKey,
                       RowRenderer renderRow, bool followEnd, const String& emptyText) {
    Rect area{};
    if (!layout.Reserve(height, area)) {
        SetItems({}, 0);
        return false;
    }
    SetItems(area, itemCount);
    if (followEnd) {
        ScrollToEnd();
    }
    const String key = contentCacheKey + ":" + String(itemCount) + ":" + String(FirstVisibleIndex()) + ":" +
                       String(Colors::Accent()) + ":" + emptyText;
    layout.Custom(area, key, [this, area, itemCount, renderRow, emptyText]() {
        Render(area, itemCount, renderRow, emptyText);
    });
    return true;
}

// Schedule the list viewport and cache key
bool ScrollList::ScheduleViewport(Layout& layout, int height, int itemCount, bool followEnd,
                                 const String& emptyText, const RowScheduler& scheduleRow) {
    Rect area{};
    if (!layout.Reserve(height, area)) {
        SetItems({}, 0);
        return false;
    }
    SetItems(area, itemCount);
    if (followEnd) {
        ScrollToEnd();
    }

    const int contentWidth = max(0, area.w - ContentRightInset());
    const int slots = VisibleCount();
    if (contentWidth == 0 || slots == 0 || rowHeight < 3 || totalItemCount == 0) {
        layout.Custom(area, String("viewport:empty:") + emptyText + ":" + String(totalItemCount),
                      [area, emptyText, itemCount]() {
            Display().fillRect(area.x, area.y, area.w, area.h, Colors::BG);
            if (itemCount <= 0 && emptyText.length() && area.w > 8 && area.h >= 12) {
                label(FitSingleLine(emptyText, area.w - 8), area.x + 4, area.y + 4, Colors::MUTED);
            }
        });
        return true;
    }

    for (int slot = 0; slot < slots; ++slot) {
        const Rect row{area.x, area.y + slot * rowHeight, contentWidth, rowHeight - 2};
        const int index = firstVisibleIndex + slot;
        if (index < totalItemCount) {
            scheduleRow(row, index);
        } else {
            layout.Custom(row, "viewport:blank", [row]() {
                Display().fillRect(row.x, row.y, row.w, row.h, Colors::BG);
            });
        }
    }

    const Rect track{area.x + contentWidth, area.y, ContentRightInset(), area.h};
    const int maxIndex = MaxFirstVisibleIndex();
    const int thumbHeight = maxIndex > 0 ? min(area.h, max(8, area.h * slots / totalItemCount)) : 0;
    const int thumbOffset = maxIndex > 0 ? (area.h - thumbHeight) * firstVisibleIndex / maxIndex : 0;
    const String key = String("viewport:track:") + String(thumbHeight) + ":" + String(thumbOffset);
    layout.Custom(track, key, [track, thumbHeight, thumbOffset]() {
        Display().fillRect(track.x, track.y, track.w, track.h, Colors::BG);
        if (thumbHeight > 0) {
            const int x = track.x + track.w - SCROLLBAR_WIDTH;
            Display().fillRect(x, track.y, SCROLLBAR_WIDTH, track.h, Colors::PANEL);
            Display().fillRect(x, track.y + thumbOffset, SCROLLBAR_WIDTH, thumbHeight, Colors::Accent());
        }
    });

    return true;
}

#pragma endregion Rendering

}
