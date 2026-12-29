#include "TouchUI/components/table.h"
#include "TouchUI/components/layout.h"
#include "TouchUI/renderer/display.h"

namespace UI {
#pragma region Rendering

    // Render table rows using column widths
    void Table::DrawRow(const Rect& row, const Columns& columns, const Cells& cells) {
        if (row.w <= 0 || row.h < 8 || columns.empty()) {
            return;
        }
        unsigned int totalColumnWeight = 0;
        for (const auto& column : columns) {
            totalColumnWeight += column.weight;
        }
        if (!totalColumnWeight) {
            return;
        }

        unsigned int usedColumnWeight = 0;
        for (size_t columnIndex = 0; columnIndex < columns.size() && columnIndex < cells.size(); ++columnIndex) {
            const int left = row.x + static_cast<int>(static_cast<uint64_t>(row.w) * usedColumnWeight / totalColumnWeight);
            usedColumnWeight += columns[columnIndex].weight;
            const int right = row.x + static_cast<int>(static_cast<uint64_t>(row.w) * usedColumnWeight / totalColumnWeight);
            const int width = right - left - 6;
            if (width <= 0) {
                continue;
            }
            const String text = FitSingleLine(cells[columnIndex].text, width, 1);
            const int textWidth = static_cast<int>(text.length()) * 6;
            int x = left + 3;
            if (columns[columnIndex].alignment == TextAlignment::Right) {
                x = right - 3 - textWidth;
            } else if (columns[columnIndex].alignment == TextAlignment::Center) {
                x = left + (right - left - textWidth) / 2;
            }
            label(text, x, row.y + (row.h - 8) / 2, cells[columnIndex].color);
        }
    }

    namespace {
        String RowKey(const Table::Columns& columns, const Table::Cells& cells, int inset) {
            String key = "table-row:" + String(inset);
            for (const auto& col : columns) {
                key += ":" + String(col.weight) + ":" + String(static_cast<int>(col.alignment));
            }
            for (const auto& cell : cells) {
                key += ":" + String(cell.text.length()) + ":" + cell.text + ":" + String(cell.color);
            }
            return key;
        }
    }

    bool Table::ScheduleRows(Layout& layout, int height, int tableRowCount,
                             RowProvider provider, bool followEnd) {
        return ScheduleViewport(layout, height, tableRowCount, followEnd, "",
            [this, &layout, &provider](const Rect& row, int index) {
                const auto cells = provider(index);
                layout.Custom(row, RowKey(columns, cells, 0), [this, row, cells]() {
                    Display().fillRect(row.x, row.y, row.w, row.h, Colors::BG);
                    DrawRow(row, columns, cells);
                });
            });
    }

    bool Table::Header(Layout& layout, int height, const Cells& cells) const {
        return Row(layout, height, columns, cells, ContentRightInset());
    }

    bool Table::Row(Layout& layout, int height, const Columns& columns, const Cells& cells,
                    int rightInset) {
        Rect area{};
        if (!layout.Reserve(height, area)) {
            return false;
        }
        const String key = RowKey(columns, cells, rightInset);
        layout.Custom(area, key, [area, columns, cells, rightInset]() {
            UI::Display().fillRect(area.x, area.y, area.w, area.h, Colors::BG);
            const Rect row{area.x, area.y, max(0, area.w - max(0, rightInset)), area.h};
            DrawRow(row, columns, cells);
        });
        return true;
    }

    bool Table::KeyValue(Layout& layout, const String& key, const String& value, uint16_t color,
                         int height) {
        return Row(layout, height, {{37}, {63}}, {{key, Colors::MUTED}, {value, color}});
    }

#pragma endregion Rendering

}
