# WiFi Scanner

A portable Wi-Fi analyzer and basic network diagnostics tool built on the ESP32-C5. Identify weak Wi-Fi coverage, inspect access points, and troubleshoot network connectivity.

## Gallery (Some pics of tools and basic setup - will later be improved)

<p align="center">
  <img src="images/img01.jpg" alt="WiFi Scanner photo 01" width="46%">
  <img src="images/img02.jpg" alt="WiFi Scanner photo 02" width="46%">
</p>

<p align="center">
  <img src="images/img03.jpg" alt="WiFi Scanner photo 03" width="46%">
  <img src="images/img04.jpg" alt="WiFi Scanner photo 04" width="46%">
</p>

<p align="center">
  <img src="images/img05.jpg" alt="WiFi Scanner photo 05" width="46%">
  <img src="images/img06.jpg" alt="WiFi Scanner photo 06" width="46%">
</p>

<p align="center">
  <img src="images/img07.jpg" alt="WiFi Scanner photo 07" width="46%">
  <img src="images/img08.jpg" alt="WiFi Scanner photo 08" width="46%">
</p>

<p align="center">
  <img src="images/img09.jpg" alt="WiFi Scanner photo 09" width="46%">
  <img src="images/img10.jpg" alt="WiFi Scanner photo 10" width="46%">
</p>

<p align="center">
  <img src="images/img11.jpg" alt="WiFi Scanner photo 11" width="46%">
  <img src="images/img12.jpg" alt="WiFi Scanner photo 12" width="46%">
</p>

<p align="center">
  <img src="images/img13.jpg" alt="WiFi Scanner photo 13" width="46%">
  <img src="images/img14.jpg" alt="WiFi Scanner photo 14" width="46%">
</p>

## Development Setup

> The existing `platformio.ini` targets `waveshare_esp32_c5_zero`, not the WiFi6 Kit. Recommend creating a fresh PlatformIO project with the correct ESP32-C5 board, then copy the `src/` and `lib/` directories into it. (I might have set it up wrong)

### Required Libraries

- Adafruit GFX Library
- Adafruit ILI9341
- Adafruit BusIO
- XPT2046_Touchscreen

## Hardware & Technology

| Component | Description |
| --- | --- |
| [Waveshare ESP32-C5-WIFI6-KIT-N16R8-M](https://rpishop.cz/650622/waveshare-esp32-c5-wifi6-kit-n16r8-m-s-piny/) | ESP32-C5 with dual-band Wi-Fi 6, 16 MB flash and 8 MB PSRAM. |
| [ILI9341 2.8" TFT display](https://www.laskakit.cz/2-8--palcovy-barevny-dotykovy-tft-lcd-displej-240x320-ili9341-spi/) | 240 × 320 SPI display with XPT2046 resistive touch controller. |
| PlatformIO | C++ development environment using the Arduino framework. |

### Pin Connections

| ESP32-C5 | ILI9341 display | XPT2046 touch | Purpose |
| --- | --- | --- | --- |
| GPIO 13 | SCK | T_CLK | Shared SPI clock |
| GPIO 23 | SDI (MOSI) | T_DIN | Shared SPI data out |
| GPIO 5 | SDO (MISO) | T_DO | Shared SPI data in |
| GPIO 14 | CS | — | Display chip select |
| GPIO 2 | DC | — | Data/command select |
| GPIO 4 | RESET | — | Display reset |
| GPIO 8 | — | T_CS | Touch chip select |
| GND | GND | — | Common ground |
| 5V or 3V3 (see note) | VCC | — | Module power |
| 3V3 (see note) | LED | — | Backlight |
| Not connected | — | T_IRQ | Touch is polled by firmware |

> [!IMPORTANT]
> Signal pin assignments match `src/config/hardware.h`. The ESP32 and display use 3.3 V logic. According to the display supplier, the standard module uses 5 V at VCC with jumper J1 open, or 3.3 V with J1 bridged.

References: [Waveshare board pinout and resources](https://docs.waveshare.com/ESP32-C5-WIFI6-KIT) · [Display specifications and power notes](https://www.laskakit.cz/en/2-8--palcovy-barevny-dotykovy-tft-lcd-displej-240x320-ili9341-spi/)

## Features

- Scan nearby 2.4 GHz and 5 GHz Wi-Fi networks.
- Inspect network details, signal strength, channels, and security.
- Connect to, disconnect from, and remember networks.
- Automatically reconnect to saved networks.
- Monitor device information and connection status.
- Customize the UI accent color and calibrate the touchscreen.

## Network Tools

| Tool | Description |
| --- | --- |
| Ping | Measure latency and packet loss. |
| Traceroute | Identify network hops to a destination. |
| Signal Monitor | Track Wi-Fi signal strength over time. |
| Channel Analyzer | Identify channel usage by nearby access points. |
| AP Locator | Estimate proximity to an access point using RSSI. |
| LAN Discovery | Discover responsive devices on the local network. |
| DNS Lookup | Resolve hostnames to IP addresses. |
| TCP Test | Check connectivity to a host and port. |
| Subnet Calculator | Calculate IPv4 network and host ranges. |
| Network Health | Test gateway, internet and DNS connectivity. |
| Wi-Fi Activity | Monitor observed wireless frame activity. |
| Event Log | Review Wi-Fi connection and radio events. |

## Code architecture

| Directory | Functionality |
| --- | --- |
| `src/app/` | Application lifecycle, navigation and shared device state. |
| `src/pages/` | Individual screens and user interactions. |
| `src/services/` | Wi-Fi management and network diagnostic operations. |
| `src/hardware/` | Display, SPI initialization and touch input. |
| `src/domain/` | Shared data structures and types. |
| `src/config/` | Hardware pins, network settings and application text. |
| `src/utils/` | Storage, networking and utility functions. |
| `lib/TouchUI/` | Independent, reusable UI component library. |
| `tests/host/` | Host-side UI regression tests. |

- **Application** coordinates services and input.
- **DeviceState** provides a shared Wi-Fi snapshot.
- **Navigation** manages page transitions and rendering.

### TouchUI

A reusable UI library built for Adafruit GFX. Contains layouts, buttons, cards, lists, tables, graphs, keyboards and touch callbacks. Incremental rendering redraws only changed components, reducing unnecessary SPI display traffic.

## Planned and Completed Features

### ✅ Completed

- Scan available Wi-Fi networks (2.4 GHz and 5 GHz)
- Connect to and disconnect from Wi-Fi networks
- Remember networks and automatically reconnect
- Display network and device information
- Ping
- Traceroute
- DNS lookup
- TCP connection testing
- Subnet calculator
- Network health diagnostics
- Wi-Fi signal strength monitoring
- Wi-Fi channel analyzer
- Wi-Fi event logging
- Touchscreen calibration
- Customizable UI color theme
- Reusable TouchUI library

### 🟡 Partially Completed

- LAN discovery — basic device discovery
- AP locator — RSSI-based proximity estimation
- Wi-Fi activity monitor — basic wireless frame statistics

### ❌ Not implemented
- Files for 3D printed case 
- Wi-Fi dead zone mapping
    - with 2D preview and 3D preview
- Extended network device identification
- Bluetooth LE scanner
- BLE GATT explorer
- BLE battery reader
- Export network diagnostic results
- Persistent measurement history
- Wi-Fi extender mode
- RJ45 connectors for testing wired networks and testing RJ45 connectors
