#include "TouchUI/components/layout.h"
#include "TouchUI/renderer/display.h"

#include "TouchUI/renderer/ui.h"

namespace UI {
#pragma region Frame Lifecycle

Layout::Layout(const Rect& bounds, int padding, int gap)
    : bounds(bounds), padding(max(0, padding)), gap(max(0, gap)), nextElementY(bounds.y + max(0, padding)) {
}

void Layout::Reset() {
    previousFrame.clear();
    Begin();
}

// Prepare a new layout frame
void Layout::Begin() {
    nextElementY = bounds.y + padding;
    touchActions.Clear();
    pendingFrame.clear();
}

#pragma endregion Frame Lifecycle

#pragma region Appearance Comparison

namespace {
    bool HaveSameBounds(const Rect& a, const Rect& b) {
        return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
    }

}

bool Layout::Visual::HasSameAppearance(const Visual& other) const {
    return HaveSameBounds(bounds, other.bounds) && kind == other.kind && text == other.text &&
           color == other.color && size == other.size && border == other.border && icon == other.icon;
}

#pragma endregion Appearance Comparison

#pragma region Custom Components

void Layout::Custom(const Rect& area, const String& key, Action draw, Action onTap) {
    pendingFrame.push_back({area, Kind::Custom, key, 0, 0, Colors::Accent(), std::move(draw), UI::Icon::None, false});
    OnTap(area, std::move(onTap));
}

void Layout::OnTap(const Rect& area, Action onTap) {
    touchActions.Add(area, std::move(onTap));
}

#pragma endregion Custom Components

#pragma region Rendering

// Redraw only changed or overlapping visuals
void Layout::Commit() {
    const auto overlaps = [](const Rect& a, const Rect& b) {
        return a.w > 0 && a.h > 0 && b.w > 0 && b.h > 0 &&
               a.x < b.x + b.w && b.x < a.x + a.w &&
               a.y < b.y + b.h && b.y < a.y + a.h;
    };

    for (size_t i = 0; i < pendingFrame.size(); ++i) {
        auto& next = pendingFrame[i];
        next.redraw = i >= previousFrame.size() || !next.HasSameAppearance(previousFrame[i]);
    }

    // Clear visuals that are no longer in the same position
    for (size_t i = 0; i < previousFrame.size(); ++i) {
        const auto& previous = previousFrame[i];
        if (i < pendingFrame.size()) {
            const auto& next = pendingFrame[i];
            if (previous.HasSameAppearance(next)) {
                continue;
            }
            if (previous.kind == next.kind && previous.kind != Kind::Label &&
                HaveSameBounds(previous.bounds, next.bounds)) {
                continue;
            }
        }

        Rect erased = previous.bounds;
        if (previous.kind == Kind::Label) {
            erased.w = min(erased.w, static_cast<int>(previous.text.length()) * 6 * previous.size);
            erased.h = min(erased.h, 8 * previous.size);
        }
        if (erased.w <= 0 || erased.h <= 0) {
            continue;
        }
        Display().fillRect(erased.x, erased.y, erased.w, erased.h, Colors::BG);
        for (auto& next : pendingFrame) {
            if (overlaps(erased, next.bounds)) {
                next.redraw = true;
            }
        }
    }

    for (size_t i = 0; i < pendingFrame.size(); ++i) {
        auto& visual = pendingFrame[i];
        if (visual.redraw) {
            switch (visual.kind) {
                case Kind::Label:
                    label(visual.text, visual.bounds.x, visual.bounds.y, visual.color, visual.size);
                    break;
                case Kind::Button:
                    button(visual.bounds, visual.text, visual.color, visual.size, {}, visual.icon);
                    break;
                case Kind::Custom:
                    if (visual.draw) {
                        visual.draw();
                    }
                    break;
            }
            for (size_t j = i + 1; j < pendingFrame.size(); ++j) {
                if (overlaps(visual.bounds, pendingFrame[j].bounds)) {
                    pendingFrame[j].redraw = true;
                }
            }
        }
        visual.draw = nullptr;
    }
    // Keep the current frame for the next comparison
    previousFrame.swap(pendingFrame);
    pendingFrame.clear();
}

#pragma endregion Rendering

#pragma region Layout Calculations

int Layout::GetContentX() const {
    return bounds.x + padding;
}

int Layout::GetContentWidth() const {
    return bounds.w - padding * 2;
}

bool Layout::CanFitHeight(int height) const {
    return height > 0 && GetContentWidth() > 0 && nextElementY + height <= bounds.y + bounds.h - padding;
}

void Layout::AdvanceCursor(int height) {
    nextElementY += height + gap;
}

bool Layout::Space(int height) {
    if (!CanFitHeight(height)) {
        return false;
    }

    nextElementY += height;

    return true;
}

bool Layout::Reserve(int height, Rect& area) {
    if (!CanFitHeight(height)) {
        return false;
    }

    area = Rect{GetContentX(), nextElementY, GetContentWidth(), height};

    AdvanceCursor(height);

    return true;
}

#pragma endregion Layout Calculations

#pragma region Button

void Layout::ScheduleButton(const Rect& buttonBounds, const ButtonItem& item) {
    pendingFrame.push_back({buttonBounds, Kind::Button, item.text, item.color, item.textSize,
                            Colors::Accent(), nullptr, item.icon, false});

    OnTap(buttonBounds, item.onTap);
}

bool Layout::Button(const String& text, int height, uint16_t color, Action onTap, uint8_t textSize,
                    UI::Icon icon) {
    return Row(height, {{text, color, onTap, textSize, icon}});
}

#pragma endregion Button

#pragma region Row

Layout::RowBuilder::RowBuilder(Layout& layout, int height) : layout(&layout), height(height) {
}

Layout::RowBuilder::RowBuilder(RowBuilder&& other)
    : layout(other.layout), height(other.height), items(std::move(other.items)) {

    other.layout = nullptr;
}

Layout::RowBuilder& Layout::RowBuilder::Add(ButtonItem item) {
    if (layout) {
        items.push_back(std::move(item));
    }
    return *this;
}

Layout::RowBuilder& Layout::RowBuilder::Add(const String& text, uint16_t color, Action onTap,
                                            uint8_t textSize, UI::Icon icon) {
    return Add(ButtonItem{text, color, std::move(onTap), textSize, icon});
}

Layout::RowBuilder& Layout::RowBuilder::AddIf(bool condition, ButtonItem item) {
    if (condition) {
        Add(std::move(item));
    }
    return *this;
}

Layout::RowBuilder& Layout::RowBuilder::AddIf(bool condition, const String& text, uint16_t color,
                                              Action onTap, uint8_t textSize, UI::Icon icon) {
    if (condition) {
        Add(text, color, std::move(onTap), textSize, icon);
    }
    return *this;
}

bool Layout::RowBuilder::Build() {
    if (!layout) {
        return false;
    }

    Layout* ownerLayout = layout;

    layout = nullptr;
    const bool result = ownerLayout->Row(height, items);
    items.clear();
    return result;
}

Layout::RowBuilder Layout::Row(int height) {
    return RowBuilder(*this, height);
}

bool Layout::Row(int height, std::initializer_list<ButtonItem> items) {
    return ScheduleButtonRow(height, items.begin(), static_cast<int>(items.size()));
}

bool Layout::Row(int height, const std::vector<ButtonItem>& items) {
    return ScheduleButtonRow(height, items.data(), static_cast<int>(items.size()));
}

// Divide the available row width between buttons
bool Layout::ScheduleButtonRow(int height, const ButtonItem* items, int buttonCount) {
    if (buttonCount == 0 || !CanFitHeight(height)) {
        return false;
    }

    const int availableWidth = GetContentWidth() - gap * (buttonCount - 1);

    if (availableWidth < buttonCount) {
        return false;
    }

    const int buttonWidth = availableWidth / buttonCount;

    int remainingPixels = availableWidth % buttonCount;

    int currentX = GetContentX();

    for (int buttonIndex = 0; buttonIndex < buttonCount; ++buttonIndex) {
        const auto& item = items[buttonIndex];

        int width = buttonWidth;

        if (remainingPixels > 0) {
            ++width;
            --remainingPixels;
        }

        const Rect buttonBounds{currentX, nextElementY, width, height};

        ScheduleButton(buttonBounds, item);

        currentX += width + gap;
    }

    AdvanceCursor(height);

    return true;
}

#pragma endregion Row

#pragma region Label

bool Layout::Label(const String& text, uint16_t color, uint8_t textSize, int height, Action onTap) {
    if (!CanFitHeight(height)) {
        return false;
    }

    if (!textSize || height < 8 * textSize) {
        return false;
    }
    const Rect area{GetContentX(), nextElementY, GetContentWidth(), height};
    pendingFrame.push_back({area, Kind::Label, UI::FitSingleLine(text, area.w, textSize), color, textSize, 0,
                            nullptr, UI::Icon::None, false});
    OnTap(area, std::move(onTap));

    AdvanceCursor(height);

    return true;
}

#pragma endregion Label

#pragma region Touch Input

bool Layout::HandleTap(const Point& touchPosition) {
    return touchActions.HandleTap(touchPosition);
}

#pragma endregion Touch Input

}
