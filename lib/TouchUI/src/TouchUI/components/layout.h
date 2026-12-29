#pragma once

#include <Arduino.h>
#include <functional>
#include <initializer_list>
#include <utility>
#include <vector>

#include "TouchUI/core/types.h"
#include "TouchUI/renderer/ui.h"

namespace UI {

// Frame based layout with incremental rendering
class Layout {
public:
    using Action = UI::Action;

    struct ButtonItem {
        String text;
        uint16_t color;
        Action onTap;
        uint8_t textSize;
        UI::Icon icon;

        ButtonItem(const String& text, uint16_t color, Action onTap = nullptr, uint8_t textSize = 2,
                   UI::Icon icon = UI::Icon::None)
            : text(text), color(color), onTap(onTap), textSize(textSize), icon(icon) {}
    };

    class RowBuilder {
    public:
        RowBuilder(const RowBuilder&) = delete;
        RowBuilder& operator=(const RowBuilder&) = delete;
        RowBuilder(RowBuilder&& other);
        RowBuilder& operator=(RowBuilder&&) = delete;

        RowBuilder& Add(ButtonItem item);
        RowBuilder& Add(const String& text, uint16_t color, Action onTap = nullptr, uint8_t textSize = 2,
                        UI::Icon icon = UI::Icon::None);
        RowBuilder& AddIf(bool condition, ButtonItem item);
        RowBuilder& AddIf(bool condition, const String& text, uint16_t color, Action onTap = nullptr,
                          uint8_t textSize = 2, UI::Icon icon = UI::Icon::None);

        bool Build();

    private:
        friend class Layout;
        RowBuilder(Layout& layout, int height);

        Layout* layout;
        int height;
        std::vector<ButtonItem> items;
    };

    RowBuilder Row(int height);

    Layout(const Rect& bounds, int padding = 5, int gap = 4);

    void Reset();
    void Begin();
    void Commit();

    void Custom(const Rect& area, const String& key, Action draw, Action onTap = nullptr);

    void OnTap(const Rect& area, Action onTap);

    bool Button(const String& text, int height, uint16_t color, Action onTap = nullptr, uint8_t textSize = 2,
                UI::Icon icon = UI::Icon::None);

    bool Row(int height, std::initializer_list<ButtonItem> items);

    bool Row(int height, const std::vector<ButtonItem>& items);

    bool Label(const String& text, uint16_t color, uint8_t textSize = 2, int height = 18,
               Action onTap = nullptr);

    bool Space(int height);

    bool Reserve(int height, Rect& area);

    bool HandleTap(const Point& touchPosition);

private:
    enum class Kind { Label, Button, Custom };

    // Cached appearance of a UI element
    struct Visual {
        Rect bounds;
        Kind kind;
        String text;
        uint16_t color;
        uint8_t size;
        uint16_t border;
        Action draw;
        UI::Icon icon;
        bool redraw;

        bool HasSameAppearance(const Visual& other) const;
    };

    std::vector<Visual> previousFrame;
    std::vector<Visual> pendingFrame;

    Rect bounds;

    int padding;
    int gap;
    int nextElementY;

    UI::ActionList touchActions;

    int GetContentX() const;

    int GetContentWidth() const;

    bool CanFitHeight(int height) const;

    void AdvanceCursor(int height);

    bool ScheduleButtonRow(int height, const ButtonItem* items, int buttonCount);

    void ScheduleButton(const Rect& buttonBounds, const ButtonItem& item);
};

}
