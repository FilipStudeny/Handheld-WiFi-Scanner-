#pragma once

#include "types.h"

class Navigation;

// Common interface for all application pages
class PageBase {
public:
    virtual ~PageBase() = default;

    PageBase(const PageBase&) = delete;
    PageBase& operator=(const PageBase&) = delete;

    Page Id() const { return id; }

    const char* Title() const { return title; }

    virtual void OnEnter() {}
    virtual void OnExit() {}

    virtual void Render(Layout& layout) = 0;

    virtual void Update() {}

    virtual bool HandleTap(const Point&) { return false; }

    virtual bool HandleSwipe(const Point&, const Point&) { return false; }

    virtual bool HandleBack() { return false; }

protected:
#pragma region Shared State

    PageBase(Navigation& navigation, Page id, const char* title)
        : navigation(navigation), id(id), title(title) {}

    Navigation& navigation;

#pragma endregion Shared State

private:
    const Page id;

    const char* const title;
};
