#pragma once

#include <vector>
#include <initializer_list>
#include "TouchUI/core/types.h"
#include "TouchUI/components/scroll_list.h"

namespace UI {
    // Scrollable table with configurable columns
    class Table : public ScrollList {
    public:
        using Cells = std::vector<TableCell>;
        using Columns = std::vector<TableColumn>;
        using RowProvider = std::function<Cells(int)>;

        Table(int rowHeight, std::initializer_list<TableColumn> columns)
            : ScrollList(rowHeight), columns(columns) {}

        bool ScheduleRows(Layout& layout, int height, int tableRowCount, RowProvider provider, bool followEnd = false);

        bool Header(Layout& layout, int height, const Cells& cells) const;

        static bool Row(Layout& layout, int height, const Columns& columns, const Cells& cells,
                        int rightInset = 0);
        static bool KeyValue(Layout& layout, const String& key, const String& value,
                             uint16_t color = Colors::WHITE, int height = 16);

        static void DrawRow(const Rect& row, const Columns& columns, const Cells& cells);

    private:
        Columns columns;
    };
}
