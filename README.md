# ESP Engineering Lab

## Overview

ESP Engineering Lab is a multi-node ESP32 engineering project designed to combine embedded systems, networking, hardware monitoring, and camera communication into one central engineering platform.

The project currently consists of two main hardware nodes:

- **ESP32-WROOM-32:** Main Command Center with an OLED display, Wi-Fi monitoring, and a browser-based web dashboard.
- **ESP32-S3-N16R8:** Camera Node equipped with an OV3660 camera sensor and PSRAM, responsible for image capture and camera streaming.

The long-term goal is to build a connected engineering lab where multiple ESP32 devices communicate and share information through a central interface.

---

## System Architecture

| Component | Responsibility | Status |
|---|---|---|
| ESP32-WROOM-32 | Main Command Center | 🟢 |
| OLED Display | Displays system information | 🟢 |
| Web Dashboard | Browser-based monitoring interface | 🟢 |
| ESP32-S3-N16R8 | Camera Node | 🟢 |
| OV3660 Camera | Image capture | 🟢 |
| PSRAM | Camera frame storage | 🟢 |
| Wi-Fi Communication | Network connectivity | 🟢 |
| Camera Streaming | Independent camera stream | 🟢 |
| Dashboard Camera Integration | Display camera stream inside the main dashboard | ⏳ |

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
| Independent camera streaming | 🟡/ 🟢|
| Download speed testing | 🟡 |
| Upload speed testing | ⏳ |
| Camera stream integration into web dashboard | ⏳ |

**Legend:**
- 🟢 Completed
- 🟡 In progress
- ⏳ Planned

---

## Network Monitoring

The Command Center is being developed to monitor important network metrics and provide information about the ESP32's Wi-Fi connection.

### 1. Wi-Fi Signal Strength (RSSI)

The system measures the Received Signal Strength Indicator (RSSI) in dBm.

RSSI indicates the strength of the Wi-Fi signal received by the ESP32.

- A value closer to 0 generally indicates a stronger signal.
- A more negative value generally indicates a weaker signal.
- Measurements fluctuate as wireless conditions change.

The RSSI measurement is synchronized between the OLED display and the browser dashboard.

### 2. Download Speed

The project includes a download speed testing feature that measures data transfer performance.

The calculation uses:

`Mbps = (bytes × 8) / (time in seconds × 1,000,000)`

This converts the transferred data from bytes into megabits per second.

**Status:** In progress.

### 3. Upload Speed

Upload speed testing is planned as a future feature.

The objective is to measure how quickly the ESP32 can transmit data to another device on the network.

**Status:** Planned.

---

## Camera System

The camera system uses the ESP32-S3-N16R8 together with an OV3660 camera sensor.

The camera node is responsible for:

- Initializing the camera driver.
- Detecting and using PSRAM for frame storage.
- Capturing camera frames.
- Handling JPEG image data.
- Transmitting camera data.
- Providing an independent camera stream.

The camera hardware and independent streaming functionality have been tested successfully.

### Dashboard Integration

The remaining objective is to display the camera stream directly inside the WROOM web dashboard.

The camera node and the Command Center currently operate as separate devices. Integrating their interfaces into one dashboard remains a future development task.

**Status:** Planned.

---

## Hardware and Software

### Hardware

- ESP32-WROOM-32
- ESP32-S3-N16R8
- OV3660 camera sensor
- Integrated OLED display
- Wi-Fi connectivity
- PSRAM

### Software and Libraries

- PlatformIO
- Arduino Framework
- C++
- HTML
- CSS
- JavaScript
- Adafruit GFX
- Adafruit SSD1306
- ESP32 Wi-Fi libraries
- ESP32 WebServer

---

## Project Goals

The long-term vision is to expand ESP Engineering Lab into three interconnected areas:

### 1. NETWORK LAB
- Wi-Fi monitoring
- IP information
- Signal strength measurements
- Network diagnostics
- Data transfer measurements

### 2. CYBERSECURITY LAB
- Device inventory
- Service diagnostics
- Network telemetry
- Defensive security experiments
- Embedded network monitoring

### 3. ESP ENGINEERING LAB
- OLED interfaces
- Hardware buttons and input
- Sensor integration
- Camera systems
- Modular embedded applications

---

## Development Milestone — 2026

This project represents an important step in learning embedded systems and practical engineering.

During development, the project progressed from basic ESP32 initialization to a functioning multi-device setup involving:

- Embedded C++ programming.
- OLED display development.
- Wi-Fi connectivity and monitoring.
- HTTP server development.
- Browser-based dashboards.
- Serial communication between devices.
- Camera initialization and image capture.
- JPEG image transmission.
- Independent camera streaming.
- Hardware and software debugging.

The camera stream integration into the central dashboard, upload speed testing, and further cybersecurity modules remain future objectives.

**The foundation is built. The next stage is expansion.**
