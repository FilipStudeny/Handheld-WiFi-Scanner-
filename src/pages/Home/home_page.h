#pragma once

#include "constants.h"

#include "pages/Base/page_base.h"

// Main menu of the application
class HomePage final : public PageBase {
public:
    explicit HomePage(Navigation& navigation)
        : PageBase(navigation, Page::Home, Messages::Home::MSG_ESP32_C5) {}

    void Render(Layout& layout) override;
};
