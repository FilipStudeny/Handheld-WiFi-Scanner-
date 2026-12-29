# TouchUI

A lightweight, reusable immediate-mode-style UI library for Arduino and Adafruit GFX. It retains a visual cache between frames and sends only changed elements to the display. Touch coordinates are supplied by the application, so the library does not depend on XPT2046, ESP32, Wi-Fi, Preferences, or any scanner-specific code.

## Install

For PlatformIO, copy the entire `TouchUI` directory into your project's `lib/` directory. Add the Adafruit GFX library and your display driver's dependency. For applications using this scanner, both are already configured.

## Basic usage

After initializing your display and setting its rotation, bind it once using `UI::Initialize(display)`. The display object must outlive the UI. Use the classic GFX font; text measurements are based on its fixed 6 × 8 pixel character cell.

```cpp
#include <TouchUI.h>

UI::Layout layout({0, 0, 320, 240});
int counter = 0;

void Render() {
    layout.Begin();
    layout.Label("Count: " + String(counter), UI::Colors::WHITE);
    layout.Button("Increase", 36, UI::Colors::Accent(), [] {
        ++counter;
        Render();
    });
    layout.Commit();
}

void OnTouch(int x, int y) {
    layout.HandleTap({x, y});
}
```

Call `UI::Initialize(display)` and `Render()` from your setup after initializing the hardware. Call `OnTouch` from your calibrated touch driver. A button's callback may safely start a new frame.

## Components

| Component | Purpose |
|---|---|
| `UI::Layout` | Vertical layout with rows, reusable buttons, labels, custom drawing and touch routing |
| `UI::List` | Scrollable list with optional icons and two lines per item |
| `UI::Table` | Weighted columns, scrolling rows, key/value rows |
| `UI::Keyboard` | Touch keyboard with letters, numbers, symbols, and password mode |
| `UI::Card` | Icon, title, subtitle and optional action |
| `UI::MenuGrid` | Grid of buttons |
| `UI::ProgressBar` | Progress indicator |
| Graph functions | Line graph, bar graph and semicircular gauge |
| `UI::ActionList` | Touch callback registry, independent of hardware |
| `UI::Colors` | RGB565 palette and configurable accent color |

## Rendering contract

- Begin a frame, schedule components, and commit the frame on the same thread.
- After an external framebuffer clear or page change, call `Layout::Reset()` and render again. Reset invalidates the cache; it does not clear the physical display.
- `Custom` takes a stable appearance key. Change the key whenever the custom visual changes, and ensure the callback paints its reserved area. Frame-local draw callbacks are discarded after commit.
- List and table providers are called for visible entries during frame construction. Their text, colors, layout, and scroll position determine which rows must be drawn.
- The display binding is a single shared instance. The keyboard uses a 192-pixel-tall, landscape-oriented layout and requires sufficient width; its default fit is 320 × 240 with a 30-pixel header.
- UI and touch callbacks are intended for a single rendering task. Network activity and physical touch processing remain responsibilities of the application.

No full-screen framebuffer is allocated by TouchUI.
