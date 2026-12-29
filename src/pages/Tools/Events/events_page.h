#pragma once

#include "pages/Base/page_base.h"
#include "TouchUI/components/list.h"
#include "services/NetworkEventLog/NetworkEventLog.h"

// Displays WiFi events captured while the page is open
class EventsPage final : public PageBase {
public:
    explicit EventsPage(Navigation& navigation);
    void OnEnter() override;
    void OnExit() override;
    void Render(Layout& layout) override;
    void Update() override;
    bool HandleTap(const Point& point) override;
    bool HandleSwipe(const Point& start, const Point& end) override;
    bool HandleBack() override;

private:
    NetworkEventLog networkEventLog;

    NetworkEventLog::Snapshot eventHistorySnapshot{};
    UI::List eventList{30};
    enum class View { List, Detail, ConfirmClear };
    View currentView = View::List;
    NetworkEventLog::Entry selectedEvent{};
};
