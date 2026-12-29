#include "TouchUI/components/list.h"
#include "TouchUI/components/layout.h"
#include "TouchUI/renderer/display.h"

namespace UI {
#pragma region Rendering

    // Render visible items in a scrollable list
    void List::DrawItem(const Rect& row, const ListItem& item) const {
        if (row.w < 8 || row.h < 8) {
            return;
        }
        if (style == ListRowStyle::Rounded) {
            UI::Display().fillRoundRect(row.x, row.y, row.w, row.h, 3, Colors::PANEL);
        } else if (style == ListRowStyle::Panel) {
            UI::Display().fillRect(row.x, row.y, row.w, row.h, Colors::PANEL);
        }
        const int padding = style == ListRowStyle::Plain ? 0 : 4;
        const int left = row.x + padding;
        int right = row.x + row.w - padding;
        const bool twoLines = item.subtitle.length() && row.h >= 20;
        const int titleY = twoLines ? row.y + 2 : row.y + (row.h - 8) / 2;
        if (item.trailingIcon != Icon::None && row.w >= 24 && row.h >= 12) {
            right -= 12;
            DrawIcon(item.trailingIcon, {right, row.y + (row.h - 12) / 2}, 12, item.trailingColor);
            right -= 4;
        }
        if (item.trailing.length()) {
            const String text = FitSingleLine(item.trailing, max(0, (right - left) / 2), 1);
            right -= static_cast<int>(text.length()) * 6;
            label(text, right, titleY, item.trailingColor);
            right -= 4;
        }
        label(FitSingleLine(item.title, max(0, right - left), 1), left, titleY, item.titleColor);
        if (twoLines) {
            const int width = row.w - 2 * padding - (item.trailingIcon != Icon::None ? 16 : 0);
            label(FitSingleLine(item.subtitle, max(0, width), 1), left, row.y + row.h - 10,
                  item.subtitleColor);
        }
    }

    bool List::ScheduleItems(Layout& layout, int height, int listItemCount,
                             ItemProvider provider, bool followEnd, const String& emptyText) {
        return ScheduleViewport(layout, height, listItemCount, followEnd, emptyText,
            [this, &layout, &provider](const Rect& row, int index) {
                const auto item = provider(index);
                String key = String("list:") + String(static_cast<int>(style));
                for (const String* value : {&item.title, &item.subtitle, &item.trailing}) {
                    key += ":" + String(value->length()) + ":" + *value;
                }
                key += ":" + String(item.titleColor) + ":" + String(item.subtitleColor) +
                       ":" + String(item.trailingColor) + ":" + String(static_cast<int>(item.trailingIcon));
                layout.Custom(row, key, [this, row, item]() {
                    if (style != ListRowStyle::Panel) {
                        Display().fillRect(row.x, row.y, row.w, row.h, Colors::BG);
                    }
                    DrawItem(row, item);
                });
            });
    }

    void List::RenderItems(const Rect& area, int listItemCount, const ItemProvider& provider,
                           const String& emptyText) {
        Render(area, listItemCount, [this, &provider](const Rect& row, int itemIndex) {
            DrawItem(row, provider(itemIndex));
        }, emptyText);
    }

#pragma endregion Rendering

}
