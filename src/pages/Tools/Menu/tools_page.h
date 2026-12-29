#pragma once

#include "constants.h"

#include "pages/Base/page_base.h"

// Menu for available diagnostic tools
class ToolsPage final : public PageBase {
public:
    explicit ToolsPage(Navigation& navigation)
        : PageBase(navigation, Page::Tools, Messages::Common::MSG_TOOLS) {}
    void Render(Layout& layout) override;
    void Update() override;

private:
    bool renderedWifiConnected = false;
};
