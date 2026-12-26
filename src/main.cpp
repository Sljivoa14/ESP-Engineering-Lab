#include <secrets.h>
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WebServer.h>

WebServer server(80);

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define OLED_SDA 21
#define OLED_SCL 22

int currentRSSI = 0;
bool rssiValid = false;

unsigned long lastWiFiSample = 0;
unsigned long WiFiSampleId = 0;

bool backendOnline = false;
bool cameraOnline = false;
bool wifiConnected = false;

unsigned long lastRefresh = 0;

// DOWNLOAD TEST
float downloadSpeedMbps = 0.0;

bool downloadTestRunning = false;
bool downloadTestValid = false;

unsigned long downloadBytes = 0;
unsigned long downloadElapsedMs = 0;

int downloadHttpCode = 0;
int downloadContentLength = 0;

int downloadWiFiStatus = 0;

String downloadError = "";
String downloadTargetUrl = "";
String downloadESPIP = "";
String downloadLog = "";

char serialBuffer[64];
int bufferIndex = 0;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);


// =====================================
// OLED DASHBOARD
// =====================================

void showDashboard() {

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);

    display.setCursor(0, 0);
    display.println("ESP ENGINEERING LAB");
    display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

    display.setCursor(0, 14);
    display.print("CPU: ");
    display.print(getCpuFrequencyMhz());
    display.println(" MHz");

    display.setCursor(0, 24);
    display.print("HEAP: ");
    display.print(ESP.getFreeHeap() / 1024);
    display.println(" KB");

    display.setCursor(0, 34);
    display.print("BACKEND: ");
    display.println(backendOnline ? "ONLINE" : "OFFLINE");

    display.setCursor(0, 44);
    display.print("WIFI: ");

    if (wifiConnected && rssiValid) {

        display.print("ONLINE ");
        display.print(currentRSSI);
        display.println("dBm");

    } else {

        display.println("OFFLINE");

    }

    display.setCursor(0, 56);
    display.println("[ SYSTEM READY ]");

    display.display();
}


// =====================================
// SERIAL COMMUNICATION
// =====================================

void processSerial() {

    while (Serial.available()) {

        char c = Serial.read();

        if (c == '\n') {

            serialBuffer[bufferIndex] = '\0';

            if (strcmp(serialBuffer, "BACKEND:ONLINE") == 0) {

                backendOnline = true;

            }

            else if (strcmp(serialBuffer, "BACKEND:OFFLINE") == 0) {

                backendOnline = false;

            }

            else if (strcmp(serialBuffer, "CAMERA:ONLINE") == 0) {

                cameraOnline = true;
                Serial.println("CAMERA ONLINE");

            }

            else if (strcmp(serialBuffer, "CAMERA:OFFLINE") == 0) {

                cameraOnline = false;
                Serial.println("CAMERA OFFLINE");

            }

            bufferIndex = 0;

        }

        else if (bufferIndex < sizeof(serialBuffer) - 1) {

            serialBuffer[bufferIndex++] = c;

        }

    }

}


// =====================================
// WIFI CONNECTION
// =====================================

void connectWiFi() {

    Serial.println("Connecting to WiFi...");

    WiFi.begin(ssid, password);

    int attempts = 0;

    while (WiFi.status() != WL_CONNECTED && attempts < 20) {

        delay(500);
        Serial.print(".");

        attempts++;

    }

    if (WiFi.status() == WL_CONNECTED) {

        wifiConnected = true;

        Serial.println("\nWIFI CONNECTED!");

        Serial.print("IP ADDRESS: ");
        Serial.println(WiFi.localIP());

    } else {

        wifiConnected = false;

        Serial.println("\nWIFI CONNECTION FAILED");

    }

}


// =====================================
// WIFI METRICS
// =====================================

void updateWifiMetrics() {

    if (WiFi.status() == WL_CONNECTED) {

        wifiConnected = true;

        currentRSSI = WiFi.RSSI();
        rssiValid = true;

        WiFiSampleId++;

    } else {

        wifiConnected = false;
        rssiValid = false;

    }

}


// =====================================
// DOWNLOAD LOGGING
// =====================================

void addDownloadLog(String message) {

    Serial.println(message);

    downloadLog += message + "\n";

    if (downloadLog.length() > 3000) {

        downloadLog.remove(0, 1000);

    }

}


// =====================================
// DOWNLOAD TEST
// =====================================

void runDownloadTest() {

    downloadTestRunning = true;
    downloadTestValid = false;

    downloadBytes = 0;
    downloadSpeedMbps = 0.0;
    downloadElapsedMs = 0;

    downloadHttpCode = 0;
    downloadContentLength = 0;

    downloadError = "";
    downloadLog = "";

    downloadWiFiStatus = WiFi.status();

    downloadESPIP = WiFi.localIP().toString();

    downloadTargetUrl = DOWNLOAD_TEST_URL;

    addDownloadLog("[DOWNLOAD] Starting test...");

    addDownloadLog("[DOWNLOAD] Target: " + downloadTargetUrl);

    addDownloadLog("[DOWNLOAD] WiFi status: " + String(downloadWiFiStatus));

    addDownloadLog("[DOWNLOAD] ESP32 IP: " + downloadESPIP);

    if (downloadWiFiStatus != WL_CONNECTED) {

        downloadError = "WiFi disconnected";

        addDownloadLog("[DOWNLOAD] ERROR: WiFi disconnected");

        downloadTestRunning = false;
        return;

    }

    HTTPClient http;

    http.setTimeout(5000);

    if (!http.begin(downloadTargetUrl)) {

        downloadError = "HTTP initialization failed";

        addDownloadLog("[DOWNLOAD] ERROR: HTTP initialization failed");

        downloadTestRunning = false;
        return;

    }

    unsigned long startTime = millis();

    downloadHttpCode = http.GET();

    addDownloadLog("[DOWNLOAD] HTTP code: " + String(downloadHttpCode));

    if (downloadHttpCode < 0) {

        downloadError = http.errorToString(downloadHttpCode);

        addDownloadLog("[DOWNLOAD] Error: " + downloadError);

    }

    if (downloadHttpCode == HTTP_CODE_OK) {

        WiFiClient* stream = http.getStreamPtr();

        downloadContentLength = http.getSize();

        addDownloadLog("[DOWNLOAD] Content length: " +
                       String(downloadContentLength));

        uint8_t buffer[1024];

        stream->setTimeout(1000);

        while ((http.connected() || stream->available()) &&
               millis() - startTime < 20000) {

            int availableBytes = stream->available();

            if (availableBytes > 0) {

                int bytesToRead = min(availableBytes, (int)sizeof(buffer));

                int bytesRead = stream->readBytes(buffer, bytesToRead);

                if (bytesRead > 0) {

                    downloadBytes += bytesRead;

                }

            } else {

                delay(1);

            }

            if (downloadContentLength > 0 &&
                downloadBytes >= (unsigned long)downloadContentLength) {

                break;

            }

        }

        downloadElapsedMs = millis() - startTime;

        addDownloadLog("[DOWNLOAD] Bytes received: " +
                       String(downloadBytes));

        addDownloadLog("[DOWNLOAD] Time elapsed: " +
                       String(downloadElapsedMs) + " ms");

        if (downloadBytes > 0 &&
            downloadElapsedMs > 0 &&
            (downloadContentLength <= 0 ||
             downloadBytes >= (unsigned long)downloadContentLength)) {

            downloadSpeedMbps =
                (downloadBytes * 8.0) / downloadElapsedMs / 1000.0;

            downloadTestValid = true;

            addDownloadLog("[DOWNLOAD] Speed: " +
                           String(downloadSpeedMbps, 2) + " Mbps");

            addDownloadLog("[DOWNLOAD] TEST COMPLETED SUCCESSFULLY");

        } else {

            downloadError = "Incomplete download";

            addDownloadLog("[DOWNLOAD] ERROR: Incomplete download");

        }

    }

    http.end();

    downloadTestRunning = false;

}


// =====================================
// WEB SERVER
// =====================================

void setupWebServer() {

    // HOMEPAGE

    server.on("/", HTTP_GET, []() {

        server.send(200, "text/html", R"rawliteral(

<!DOCTYPE html>
<html lang="en">

<head>

    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">

    <title>ESP Engineering Lab</title>

    <style>

        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }

        body {
            font-family: "Courier New", monospace;
            background-color: #080b18;
            background-image:
                linear-gradient(rgba(0,225,255,0.035) 1px, transparent 1px),
                linear-gradient(90deg, rgba(0,225,255,0.035) 1px, transparent 1px);
            background-size: 35px 35px;
            color: #e6faff;
            min-height: 100vh;
        }

        header {
            padding: 24px 7%;
            border-bottom: 1px solid #17465a;
            display: flex;
            justify-content: space-between;
            align-items: center;
            background: rgba(8,11,24,0.95);
        }

        .logo {
            font-size: 20px;
            font-weight: bold;
            letter-spacing: 3px;
        }

        .logo span {
            color: #00e5ff;
            text-shadow: 0 0 12px #00e5ff;
        }

        .status {
            color: #00ff9c;
            font-size: 12px;
            letter-spacing: 2px;
        }

        main {
            max-width: 1100px;
            margin: 50px auto;
            padding: 0 25px;
        }

        .welcome {
            margin-bottom: 40px;
        }

        .welcome h1 {
            font-size: 32px;
            margin-bottom: 12px;
            text-shadow: 0 0 15px rgba(0,229,255,0.3);
        }

        .welcome p {
            color: #8ba9bd;
            line-height: 1.7;
        }

        .section-title {
            margin-bottom: 20px;
            font-size: 15px;
            letter-spacing: 3px;
            color: #00e5ff;
        }

        .grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(220px, 1fr));
            gap: 18px;
        }

        .card {
            background: rgba(13,22,42,0.95);
            border: 1px solid #17465a;
            border-radius: 4px;
            padding: 24px;
            transition: 0.25s;
            box-shadow: 0 0 15px rgba(0,229,255,0.04);
        }

        .card:hover {
            border-color: #00e5ff;
            transform: translateY(-4px);
            box-shadow: 0 0 18px rgba(0,229,255,0.16);
        }

        .card-label {
            color: #8ba9bd;
            font-size: 11px;
            margin-bottom: 15px;
            letter-spacing: 2px;
        }

        .card-value {
            font-size: 24px;
            font-weight: bold;
            color: #00e5ff;
        }

        .online {
            color: #00ff9c;
        }

        .diagnostics {
            margin-top: 45px;
        }

        .nav-card {
            display: block;
            text-decoration: none;
            color: #e6faff;
        }

        .nav-card .card-value {
            font-size: 18px;
            margin-bottom: 15px;
        }

        .nav-card p {
            color: #8ba9bd;
            font-size: 13px;
            line-height: 1.7;
        }

        .upload .card-value {
            color: #ff4fd8;
        }

        .upload:hover {
            border-color: #ff4fd8;
            box-shadow: 0 0 18px rgba(255,79,216,0.16);
        }

        /* CAMERA MODULE */

        .camera {
            margin-top: 45px;
        }

        .camera-preview {
            position: relative;
            background: #050a12;
            border: 1px solid #17465a;
            min-height: 260px;
            display: flex;
            justify-content: center;
            align-items: center;
            overflow: hidden;
            box-shadow: 0 0 20px rgba(0,229,255,0.08);
        }

        .camera-preview img {
            display: block;
            width: 100%;
            max-height: 550px;
            object-fit: contain;
        }

        .camera-status {
            padding: 12px;
            color: #00e5ff;
            font-size: 12px;
            letter-spacing: 2px;
            text-align: center;
        }

        .camera-header {
            display: flex;
            justify-content: space-between;
            align-items: center;
            margin-bottom: 15px;
            flex-wrap: wrap;
            gap: 10px;
        }

        .camera-indicator {
            color: #ff4d6d;
            font-size: 11px;
            letter-spacing: 2px;
        }

        .camera-controls {
            background: #0d162a;
            border: 1px solid #17465a;
            padding: 20px;
            margin-bottom: 15px;
        }

        .camera-controls label {
            display: block;
            color: #00e5ff;
            font-size: 11px;
            letter-spacing: 2px;
            margin-bottom: 12px;
        }

        .camera-input-row {
            display: flex;
            gap: 10px;
            flex-wrap: wrap;
        }

        .camera-controls input {
            flex: 1;
            min-width: 200px;
            padding: 13px;
            background: #080b18;
            border: 1px solid #176078;
            color: #00ff9c;
            font-family: "Courier New", monospace;
            font-size: 13px;
            outline: none;
        }

        .camera-controls input:focus {
            border-color: #00e5ff;
        }

        .camera-controls button {
            padding: 13px 20px;
            background: #00d9f5;
            color: #080b18;
            border: none;
            font-family: "Courier New", monospace;
            font-weight: bold;
            letter-spacing: 1px;
            cursor: pointer;
        }

        .camera-controls button:hover {
            background: #00ff9c;
        }

        .camera-help {
            color: #8ba9bd;
            font-size: 11px;
            margin-top: 12px;
            line-height: 1.6;
        }

        footer {
            text-align: center;
            color: #526d83;
            margin-top: 45px;
            padding: 20px;
            font-size: 11px;
            letter-spacing: 2px;
        }

        @media (max-width: 600px) {

            .camera-header {
                align-items: flex-start;
                flex-direction: column;
            }

            .camera-controls button {
                width: 100%;
            }

        }

    </style>

</head>

<body>

    <header>

        <div class="logo">
            ESP <span>ENGINEERING</span> LAB
        </div>

        <div class="status">
            ● SYSTEM ONLINE
        </div>

    </header>

    <main>

        <section class="welcome">

            <h1>Engineering Dashboard</h1>

            <p>
                Embedded systems monitoring and network diagnostics.
                <br>
                Command Center // ESP32-WROOM
            </p>

        </section>

        <!-- SYSTEM OVERVIEW -->

        <h2 class="section-title">
            SYSTEM OVERVIEW
        </h2>

        <section class="grid">

            <div class="card">
                <div class="card-label">SYSTEM STATUS</div>
                <div class="card-value online">ONLINE</div>
            </div>

            <div class="card">
                <div class="card-label">CPU FREQUENCY</div>
                <div class="card-value" id="cpu">-- MHz</div>
            </div>

            <div class="card">
                <div class="card-label">FREE HEAP</div>
                <div class="card-value" id="heap">-- KB</div>
            </div>

            <div class="card">
                <div class="card-label">WIFI SIGNAL</div>
                <div class="card-value" id="rssi">-- dBm</div>
            </div>

        </section>

        <!-- NETWORK DIAGNOSTICS -->

        <section class="diagnostics">

            <h2 class="section-title">
                NETWORK DIAGNOSTICS
            </h2>

            <div class="grid">

                <a href="/download-test" class="card nav-card">

                    <div class="card-label">
                        MODULE 01
                    </div>

                    <div class="card-value">
                        DOWNLOAD TEST →
                    </div>

                    <p>
                        Measure incoming network throughput
                        and inspect HTTP diagnostics.
                    </p>

                </a>

                <a href="/upload-test" class="card nav-card upload">

                    <div class="card-label">
                        MODULE 02
                    </div>

                    <div class="card-value">
                        UPLOAD TEST →
                    </div>

                    <p>
                        Measure outgoing network throughput.
                        Module under development.
                    </p>

                </a>

            </div>

        </section>

        <!-- CAMERA MODULE -->

        <section class="camera">

            <div class="camera-header">

                <h2 class="section-title">
                    CAMERA MODULE // LIVE FEED
                </h2>

                <div class="camera-indicator" id="cameraStatus">
                    ● DISCONNECTED
                </div>

            </div>

            <div class="camera-controls">

                <label for="cameraAddress">
                    ESP32-S3 CAMERA ADDRESS
                </label>

                <div class="camera-input-row">

                    <input
                        type="text"
                        id="cameraAddress"
                        placeholder="http://CAMERA_IP"
                        autocomplete="off"
                    >

                    <button onclick="connectCamera()">
                        CONNECT CAMERA
                    </button>

                    <button onclick="disconnectCamera()">
                        DISCONNECT
                    </button>

                </div>

                <p class="camera-help">
                    Enter the camera's base address. The /stream endpoint
                    is added automatically. Your address is saved only
                    in this browser, not in the firmware.
                </p>

            </div>

            <div class="camera-preview">

                <div id="cameraPlaceholder" class="camera-status">
                    ENTER CAMERA ADDRESS TO START STREAMING
                </div>

                <img
                    id="cameraStream"
                    style="display:none;"
                    alt="ESP32-S3 Live Camera Stream"
                >

            </div>

        </section>

    </main>

    <footer>
        ESP ENGINEERING LAB | EMBEDDED SYSTEMS PROJECT
    </footer>

    <script>

        // =====================================
        // DASHBOARD DATA
        // =====================================

        async function updateDashboard() {

            try {

                const response = await fetch('/status');
                const data = await response.json();

                document.getElementById('cpu').textContent =
                    data.cpu_mhz + ' MHz';

                document.getElementById('heap').textContent =
                    Math.round(data.free_heap / 1024) + ' KB';

            } catch (error) {

                console.log('Status update failed');

            }

            try {

                const response = await fetch('/wifi');
                const data = await response.json();

                document.getElementById('rssi').textContent =
                    data.rssi === null ? '-- dBm' : data.rssi + ' dBm';

            } catch (error) {

                console.log('WiFi update failed');

            }

        }

        updateDashboard();

        setInterval(updateDashboard, 1000);


        // =====================================
        // CAMERA STREAM MODULE
        // =====================================

        const cameraStream =
            document.getElementById("cameraStream");

        const cameraStatus =
            document.getElementById("cameraStatus");

        const cameraPlaceholder =
            document.getElementById("cameraPlaceholder");

        const cameraAddress =
            document.getElementById("cameraAddress");


        // Load previously saved address from this browser

        const savedCameraAddress =
            localStorage.getItem("espCameraAddress");

        if (savedCameraAddress) {

            cameraAddress.value = savedCameraAddress;

        }


        // CONNECT CAMERA

        function connectCamera() {

            let address = cameraAddress.value.trim();

            if (!address) {

                cameraStatus.textContent = "● ADDRESS REQUIRED";

                cameraPlaceholder.textContent =
                    "ENTER THE ESP32-S3 CAMERA ADDRESS";

                return;

            }

            try {

                const parsedURL = new URL(address);

                if (parsedURL.protocol !== "http:") {

                    throw new Error("HTTP required");

                }

                // Remove trailing slashes

                address = address.replace(/\/+$/, "");

                // Add /stream automatically

                if (!address.endsWith("/stream")) {

                    address += "/stream";

                }

            } catch (error) {

                cameraStatus.textContent = "● INVALID ADDRESS";

                cameraPlaceholder.textContent =
                    "ENTER A VALID HTTP CAMERA ADDRESS";

                return;

            }


            // Save address locally in the browser

            localStorage.setItem(
                "espCameraAddress",
                cameraAddress.value.trim()
            );


            cameraStatus.textContent = "● CONNECTING...";

            cameraStatus.style.color = "#00e5ff";

            cameraPlaceholder.style.display = "block";

            cameraPlaceholder.textContent =
                "CONNECTING TO ESP32-S3 CAMERA...";

            cameraStream.style.display = "none";

            // Start MJPEG stream

            cameraStream.src = address;

        }


        // STREAM LOADED

        cameraStream.onload = function() {

            cameraStream.style.display = "block";

            cameraPlaceholder.style.display = "none";

            cameraStatus.textContent = "● STREAM ONLINE";

            cameraStatus.style.color = "#00ff9c";

        };


        // STREAM ERROR

        cameraStream.onerror = function() {

            cameraStream.style.display = "none";

            cameraPlaceholder.style.display = "block";

            cameraPlaceholder.textContent =
                "CAMERA CONNECTION LOST";

            cameraStatus.textContent = "● DISCONNECTED";

            cameraStatus.style.color = "#ff4d6d";

        };


        // DISCONNECT CAMERA

        function disconnectCamera() {

            cameraStream.src = "";

            cameraStream.style.display = "none";

            cameraPlaceholder.style.display = "block";

            cameraPlaceholder.textContent =
                "CAMERA DISCONNECTED";

            cameraStatus.textContent = "● DISCONNECTED";

            cameraStatus.style.color = "#ff4d6d";

        }


        // Automatically reconnect if an address was saved

        if (savedCameraAddress) {

            connectCamera();

        }

    </script>

</body>
</html>

        )rawliteral");

    });


    // =====================================
    // SYSTEM STATUS
    // =====================================

    server.on("/status", HTTP_GET, []() {

        String json = "{";

        json += "\"status\":\"online\",";
        json += "\"cpu_mhz\":" + String(getCpuFrequencyMhz()) + ",";
        json += "\"free_heap\":" + String(ESP.getFreeHeap());

        json += "}";

        server.send(200, "application/json", json);

    });


    // =====================================
    // WIFI DIAGNOSTICS
    // =====================================

    server.on("/wifi", HTTP_GET, []() {

        String json = "{";

        json += "\"connected\":";
        json += wifiConnected ? "true" : "false";

        json += ",\"ip\":\"";
        json += WiFi.localIP().toString();
        json += "\"";

        json += ",\"rssi\":";
        json += rssiValid ? String(currentRSSI) : "null";

        json += ",\"sample_id\":";
        json += String(WiFiSampleId);

        json += "}";

        server.send(200, "application/json", json);

    });


    // =====================================
    // DOWNLOAD TEST PAGE
    // =====================================

    server.on("/download-test", HTTP_GET, []() {

        server.send(200, "text/html", R"rawliteral(

<!DOCTYPE html>
<html lang="en">

<head>

    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">

    <title>Download Test | ESP Engineering Lab</title>

    <style>

        * {
            box-sizing: border-box;
            margin: 0;
            padding: 0;
        }

        body {
            background: #080b18;
            background-image:
                linear-gradient(rgba(0,225,255,0.035) 1px, transparent 1px),
                linear-gradient(90deg, rgba(0,225,255,0.035) 1px, transparent 1px);
            background-size: 35px 35px;
            color: #e6faff;
            font-family: "Courier New", monospace;
            padding: 30px;
        }

        header {
            border-bottom: 1px solid #17465a;
            padding-bottom: 20px;
            margin-bottom: 35px;
        }

        .logo {
            font-size: 20px;
            font-weight: bold;
            letter-spacing: 3px;
        }

        .logo span {
            color: #00e5ff;
            text-shadow: 0 0 12px #00e5ff;
        }

        .subtitle {
            color: #8ba9bd;
            margin-top: 12px;
            font-size: 12px;
            letter-spacing: 2px;
        }

        .main {
            max-width: 1100px;
            margin: auto;
        }

        h1 {
            margin-bottom: 12px;
            font-size: 30px;
        }

        .description {
            color: #8ba9bd;
            margin-bottom: 30px;
            line-height: 1.6;
        }

        .section-title {
            color: #00e5ff;
            font-size: 14px;
            letter-spacing: 2px;
            margin-bottom: 18px;
        }

        .url-panel {
            background: #0d162a;
            border: 1px solid #17465a;
            padding: 22px;
            margin-bottom: 25px;
        }

        .url-panel label {
            display: block;
            color: #00e5ff;
            margin-bottom: 13px;
            font-size: 12px;
            letter-spacing: 2px;
        }

        .url-panel input {
            width: 100%;
            padding: 14px;
            background: #080b18;
            border: 1px solid #176078;
            color: #00ff9c;
            font-family: "Courier New", monospace;
            font-size: 14px;
            outline: none;
        }

        .url-panel input:focus {
            border-color: #00e5ff;
            box-shadow: 0 0 12px rgba(0,229,255,0.2);
        }

        .url-panel p {
            margin-top: 12px;
            color: #8ba9bd;
            font-size: 12px;
        }

        .grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(210px, 1fr));
            gap: 18px;
        }

        .card {
            background: rgba(13,22,42,0.95);
            border: 1px solid #17465a;
            padding: 23px;
        }

        .label {
            color: #8ba9bd;
            font-size: 11px;
            margin-bottom: 15px;
            letter-spacing: 2px;
        }

        .value {
            font-size: 23px;
            font-weight: bold;
            overflow-wrap: anywhere;
        }

        .green {
            color: #00ff9c;
        }

        .cyan {
            color: #00e5ff;
        }

        .red {
            color: #ff4d6d;
        }

        button {
            background: #00d9f5;
            color: #080b18;
            border: none;
            padding: 15px 28px;
            font-family: "Courier New", monospace;
            font-weight: bold;
            letter-spacing: 2px;
            cursor: pointer;
            margin: 25px 0;
            transition: 0.2s;
        }

        button:hover {
            background: #00ff9c;
            box-shadow: 0 0 18px rgba(0,255,156,0.25);
        }

        button:disabled {
            opacity: 0.5;
            cursor: wait;
        }

        .logs {
            background: #050a12;
            border: 1px solid #17465a;
            padding: 22px;
            margin-top: 20px;
        }

        .logs h2 {
            color: #00e5ff;
            margin-bottom: 18px;
            font-size: 14px;
            letter-spacing: 2px;
        }

        pre {
            color: #00ff9c;
            font-family: "Courier New", monospace;
            font-size: 12px;
            line-height: 1.8;
            white-space: pre-wrap;
            overflow-wrap: anywhere;
        }

        .back {
            display: inline-block;
            color: #00e5ff;
            text-decoration: none;
            margin-top: 30px;
            font-size: 13px;
        }

        .back:hover {
            color: #00ff9c;
        }

        footer {
            text-align: center;
            color: #526d83;
            margin-top: 45px;
            font-size: 11px;
            letter-spacing: 2px;
        }

        @media (max-width: 600px) {

            body {
                padding: 18px;
            }

        }

    </style>

</head>

<body>

<header>

    <div class="logo">
        ESP <span>ENGINEERING</span> LAB
    </div>

    <div class="subtitle">
        NETWORK DIAGNOSTICS // MODULE 01
    </div>

</header>


<main class="main">

    <h1>Download Speed Test</h1>

    <p class="description">
        Network throughput measurement and HTTP diagnostics.
        <br>
        ESP32-WROOM // INCOMING DATA
    </p>


    <h2 class="section-title">
        TEST CONFIGURATION
    </h2>


    <section class="url-panel">

        <label for="testUrl">
            DOWNLOAD TARGET URL
        </label>

        <input
            type="url"
            id="testUrl"
            placeholder="http://YOUR_PC_IP:8000/1MB.bin"
            autocomplete="url"
        >

        <p>
            Enter an HTTP URL pointing to a downloadable file.
        </p>

    </section>


    <h2 class="section-title">
        TEST RESULTS
    </h2>


    <section class="grid">

        <div class="card">
            <div class="label">TEST STATUS</div>
            <div class="value cyan" id="valid">NOT TESTED</div>
        </div>

        <div class="card">
            <div class="label">DOWNLOAD SPEED</div>
            <div class="value green" id="speed">-- Mbps</div>
        </div>

        <div class="card">
            <div class="label">DATA RECEIVED</div>
            <div class="value" id="bytes">--</div>
        </div>

        <div class="card">
            <div class="label">EXPECTED SIZE</div>
            <div class="value" id="length">--</div>
        </div>

        <div class="card">
            <div class="label">HTTP RESPONSE</div>
            <div class="value" id="http">--</div>
        </div>

        <div class="card">
            <div class="label">ELAPSED TIME</div>
            <div class="value" id="time">-- ms</div>
        </div>

        <div class="card">
            <div class="label">WIFI STATUS</div>
            <div class="value" id="wifi">--</div>
        </div>

        <div class="card">
            <div class="label">ESP32 IP</div>
            <div class="value" id="ip">--</div>
        </div>

        <div class="card">
            <div class="label">HTTP ERROR</div>
            <div class="value" id="error">None</div>
        </div>

        <div class="card">
            <div class="label">DOWNLOAD TARGET</div>
            <div class="value" id="target" style="font-size:12px">--</div>
        </div>

    </section>


    <button id="runButton" onclick="runTest()">
        RUN TEST
    </button>


    <section class="logs">

        <h2>DIAGNOSTICS / SERIAL LOG</h2>

        <pre id="logs">Waiting for test...</pre>

    </section>


    <a href="/" class="back">
        ← RETURN TO DASHBOARD
    </a>

</main>


<footer>
    ESP ENGINEERING LAB | NETWORK MONITORING
</footer>


<script>

async function runTest() {

    const button = document.getElementById("runButton");

    const url = document.getElementById("testUrl").value.trim();

    if (!url) {

        document.getElementById("logs").textContent =
            "ERROR: Enter a download URL first.";

        return;

    }

    if (!url.startsWith("http://")) {

        document.getElementById("logs").textContent =
            "ERROR: This version supports HTTP URLs only.";

        return;

    }

    button.disabled = true;
    button.textContent = "TEST RUNNING...";

    document.getElementById("logs").textContent =
        "Connecting to ESP32...";

    try {

        const response = await fetch(
            "/download-test/run?url=" + encodeURIComponent(url)
        );

        const data = await response.json();

        document.getElementById("valid").textContent =
            data.valid ? "SUCCESS" : "FAILED";

        document.getElementById("valid").className =
            data.valid ? "value green" : "value red";

        document.getElementById("speed").textContent =
            data.speed_mbps + " Mbps";

        document.getElementById("bytes").textContent =
            data.bytes.toLocaleString() + " bytes";

        document.getElementById("length").textContent =
            data.content_length.toLocaleString() + " bytes";

        document.getElementById("http").textContent =
            data.http_code;

        document.getElementById("time").textContent =
            data.elapsed_ms + " ms";

        document.getElementById("wifi").textContent =
            data.wifi_connected ? "CONNECTED" : "DISCONNECTED";

        document.getElementById("ip").textContent =
            data.esp_ip;

        document.getElementById("error").textContent =
            data.error || "None";

        document.getElementById("target").textContent =
            data.target;

        document.getElementById("logs").textContent =
            data.logs;

    } catch(error) {

        document.getElementById("logs").textContent =
            "ERROR: Could not communicate with ESP32.\n" + error;

    }

    button.disabled = false;
    button.textContent = "RUN TEST AGAIN";

}

</script>

</body>
</html>

        )rawliteral");

    });


    // =====================================
    // DOWNLOAD TEST EXECUTION
    // =====================================

    server.on("/download-test/run", HTTP_GET, []() {

        runDownloadTest();

        String json = "{";

        json += "\"valid\":" + String(downloadTestValid ? "true" : "false") + ",";
        json += "\"speed_mbps\":" + String(downloadSpeedMbps, 2) + ",";
        json += "\"bytes\":" + String(downloadBytes) + ",";
        json += "\"content_length\":" + String(downloadContentLength) + ",";
        json += "\"http_code\":" + String(downloadHttpCode) + ",";
        json += "\"elapsed_ms\":" + String(downloadElapsedMs) + ",";
        json += "\"wifi_connected\":" + String(downloadWiFiStatus == WL_CONNECTED ? "true" : "false") + ",";
        json += "\"esp_ip\":\"" + downloadESPIP + "\",";
        json += "\"target\":\"" + downloadTargetUrl + "\",";
        json += "\"error\":\"" + downloadError + "\",";
        json += "\"logs\":\"";

        String escapedLogs = downloadLog;

        escapedLogs.replace("\\", "\\\\");
        escapedLogs.replace("\"", "\\\"");
        escapedLogs.replace("\n", "\\n");
        escapedLogs.replace("\r", "");

        json += escapedLogs;

        json += "\"}";

        server.send(200, "application/json", json);

    });


    // =====================================
    // UPLOAD TEST PLACEHOLDER
    // =====================================

    server.on("/upload-test", HTTP_GET, []() {

        server.send(200, "text/html", R"rawliteral(

<!DOCTYPE html>
<html>

<head>

    <meta charset="UTF-8">

    <title>Upload Test</title>

    <style>

        body {
            background: #080b18;
            color: #e6faff;
            font-family: "Courier New", monospace;
            text-align: center;
            padding: 80px 20px;
        }

        h1 {
            color: #ff4fd8;
            margin-bottom: 20px;
        }

        p {
            color: #8ba9bd;
            margin-bottom: 20px;
        }

        a {
            color: #00e5ff;
            text-decoration: none;
        }

    </style>

</head>

<body>

    <h1>UPLOAD MODULE</h1>

    <p>STATUS: UNDER DEVELOPMENT</p>

    <p>Outgoing network throughput testing.</p>

    <a href="/">← RETURN TO DASHBOARD</a>

</body>
</html>

        )rawliteral");

    });


    server.begin();

    Serial.println("HTTP SERVER STARTED!");

    Serial.println("Open at: http://");

    Serial.println(WiFi.localIP());

}


// =====================================
// SETUP
// =====================================

void setup() {

    Serial.begin(115200);

    delay(1000);

    Serial.println("OLED TEST START");

    Wire.begin(OLED_SDA, OLED_SCL);

    Serial.println("Using SDA = 21");
    Serial.println("Using SCL = 22");

    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {

        Serial.println("OLED NOT FOUND!");

        while (true) {

            delay(1000);

        }

    }

    Serial.println("OLED FOUND!");

    // WHITE SCREEN

    display.clearDisplay();

    display.fillScreen(SSD1306_WHITE);

    display.display();

    Serial.println("WHITE SCREEN");

    delay(3000);

    // TEXT TEST

    display.clearDisplay();

    display.setTextColor(SSD1306_WHITE);

    display.setTextSize(2);

    display.setCursor(0, 0);

    display.println("WORKS !!!");

    display.setTextSize(1);

    display.setCursor(0, 30);

    display.println("ESP32 OLED");

    display.println("TEST SUCCESS");

    display.display();

    Serial.println("TEXT DRAW COMPLETE");

    connectWiFi();

    updateWifiMetrics();

    if (WiFi.status() == WL_CONNECTED) {

        setupWebServer();

    }

}


// =====================================
// MAIN LOOP
// =====================================

void loop() {

    processSerial();

    server.handleClient();

    // Update WiFi metrics every second

    if (millis() - lastWiFiSample >= 1000) {

        lastWiFiSample = millis();

        updateWifiMetrics();

    }

    // Refresh OLED every second

    if (millis() - lastRefresh >= 1000) {

        lastRefresh = millis();

        showDashboard();

    }

}


