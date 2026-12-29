#pragma once

#include <Arduino.h>
#include "TouchUI/core/geometry.h"
#include <functional>
#include "TouchUI/core/colors.h"
#include "TouchUI/core/icons.h"

namespace UI {

    using Action = std::function<void()>;
    struct ButtonContent {
        String text;
        uint8_t textSize;
        Icon icon;
        int iconSize;
    };
    // Text and appearance of a list row
    struct ListItem {
        String title;
        String subtitle;
        String trailing;
        uint16_t titleColor = Colors::WHITE;
        uint16_t subtitleColor = Colors::MUTED;
        uint16_t trailingColor = Colors::WHITE;
        Icon trailingIcon = Icon::None;
    };

    enum class ListRowStyle { Plain, Panel, Rounded };

    enum class TextAlignment { Left, Center, Right };

    // Width and alignment of a table column
    struct TableColumn {
        unsigned int weight;
        TextAlignment alignment;
        TableColumn(unsigned int weight = 1, TextAlignment alignment = TextAlignment::Left)
            : weight(weight), alignment(alignment) {}
    };

    struct TableCell {
        String text;
        uint16_t color;
        TableCell(const String& text = String(), uint16_t color = Colors::WHITE)
            : text(text), color(color) {}
    };

    // Minimum and maximum graph values
    struct GraphRange {
        int64_t minimum;
        int64_t maximum;
    };

    struct LineGraphPoint {
        int64_t value;
        bool valid;
        uint16_t color;
    };

    struct LineGraphStyle {
        uint16_t gridColor = Colors::GRID;
        uint16_t labelColor = Colors::MUTED;
        uint16_t gapColor = Colors::RED;
        int axisLabelWidth = 0;
        int tickLabelOffsetY = 4;
        size_t verticalGridStep = 0;
        int gapMarkerOffset = 2;
        int gapMarkerHeight = 0;
    };

    struct BarGraphItem {
        int64_t value;
        uint16_t color;
        String label;
    };

    struct BarGraphStyle {
        uint16_t axisColor = Colors::MUTED;
        uint16_t valueColor = Colors::WHITE;
        uint16_t labelColor = Colors::MUTED;
        int barGap = 4;
        bool showValues = true;
        bool showLabels = true;
    };

    struct GraphColorBand {
        int64_t minimum;
        uint16_t color;
    };

    struct SemicircularGraphStyle {
        int segments = 35;
        int thickness = 16;
        uint16_t activeColor = Colors::BLUE;
        uint16_t inactiveColor = Colors::PANEL;
        const GraphColorBand* bands = nullptr;
        size_t bandCount = 0;
    };
}
