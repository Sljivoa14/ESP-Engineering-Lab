# ESP Engineering Lab

## Overview

ESP Engineering Lab is a multi-node ESP32 engineering project designed to combine embedded systems, networking, hardware monitoring, and camera communication into one central dashboard.

The project currently uses three main components:

- **ESP32-WROOM-32:** Command Center with OLED display, Wi-Fi monitoring, and web dashboard.
- **ESP32-S3:** Camera Node responsible for capturing images.
- **ESP32-S3-N16R8:** Camera board with OV3660 sensor and PSRAM.

The long-term goal is to build a connected engineering lab where multiple ESP32 devices communicate and share information through a central interface.

---

## System Architecture

| Component | Responsibility | Status |
|---|---|---|
| ESP32-WROOM-32 | Main Command Center | 🟢 |
| OLED Display | Displays system information | 🟢 |
| Web Dashboard | Browser-based monitoring interface | 🟢 |
| ESP32-S3 | Camera Node | 🟢 |
| OV3660 Camera | Image capture | 🟢 |
| PSRAM | Camera frame storage | 🟢 |
| Wi-Fi Communication | Network connectivity | 🟢 |
| Camera Image Integration | Display camera images on dashboard | ⏳ |

---

## Current Development Status

| Feature | Status |
|---|---|
| ESP32-WROOM boot | 🟢 |
| OLED initialization | 🟢 |
| OLED dashboard | 🟢 |
| ESP32-S3 boot | 🟢 |
| 8 MB PSRAM detection | 🟢 |
| Camera pin configuration | 🟢 |
| Camera driver initialization | 🟢 |
| Camera frame capture | 🟢 |
| JPEG image transmission | 🟢 |
| Separate USB serial connections | 🟢 |
| Wi-Fi connection | 🟢 |
| Web server | 🟢 |
| HTML/CSS dashboard | 🟢 |
| CPU frequency monitoring | 🟢 |
| Free heap monitoring | 🟢 |
| Wi-Fi RSSI monitoring | 🟢 |
| Synchronized OLED/browser RSSI | 🟢 |
| Download speed testing | 🟡 |
| Upload speed testing | ⏳ |
| Camera image on web dashboard | ⏳ |
| Live camera streaming | ⏳ |

**Legend:**
- 🟢 Completed
- 🟡 In progress
- ⏳ Planned

---

## Network Monitoring

The Command Center is being developed to monitor three important network metrics.

### 1. Wi-Fi Signal Strength (RSSI)

RSSI measures the received Wi-Fi signal strength in dBm.

Examples:

- `-40 dBm`: Excellent signal
- `-60 dBm`: Good signal
- `-70 dBm`: Weaker signal
- `-80 dBm`: Poor signal

The ESP32 periodically retrieves RSSI using:

```cpp
WiFi.RSSI();