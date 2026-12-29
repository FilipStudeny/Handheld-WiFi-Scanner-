#pragma once

#include "constants.h"

#include <stdint.h>
#include "pages/Base/page_base.h"

// Theme and touchscreen settings
class SettingsPage final : public PageBase {
public:
    explicit SettingsPage(Navigation& navigation)
        : PageBase(navigation, Page::Settings, Messages::Common::MSG_SETTINGS) {}

    void Render(Layout& layout) override;

private:
    bool isThemeSaved = true;

    void ChangeTheme(uint16_t color);

    void Calibrate();
};
