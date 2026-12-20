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

int currentRSSI = 0;                //Stores the latest RSSI measurement.
bool rssiValid = false;             //Tells whether we have a valid measurement.

unsigned long lastWiFiSample = 0;   //Tracks when we last measured the signal.
unsigned long WiFiSampleId = 0;     // increments each time we take a new sample, used to track if the sample is still valid.

bool backendOnline = false;
bool cameraOnline = false;
bool wifiConnected = false;

unsigned long lastRefresh = 0;

//download speed test
float downloadSpeedMbps = 0.0;
bool downloadTestRunning = false;
bool downloadTestValid = false;
unsigned long downloadBytes = 0; 

char serialBuffer[64];
int bufferIndex = 0;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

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
        display.print(currentRSSI); //Received Signal Strength Indicator
        display.println("dBm");
    } 
    else {
        display.println("OFFLINE");
    }

    display.setCursor(0, 56);
    display.println("[ SYSTEM READY ]");

    display.display();
}

void processSerial(){
    while (Serial.available()){

        char c = Serial.read();

        if (c == '\n') {

            serialBuffer[bufferIndex] = '\0';

            if (strcmp(serialBuffer, "BACKEND:ONLINE") == 0) {  //strcmp() compares the received message against our protocol.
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

void updateWifiMetrics(){
    if (WiFi.status() == WL_CONNECTED){
        wifiConnected = true;

        currentRSSI = WiFi.RSSI();
        rssiValid = true;

        WiFiSampleId++;

    } else{
        wifiConnected = false;
        rssiValid = false;
    }
}

void runDownloadTest(){
    downloadTestRunning = true;
    downloadTestValid = false;
    downloadBytes = 0;
    downloadSpeedMbps = 0.0;

    if(WiFi.status() != WL_CONNECTED){
        downloadTestRunning = false;
        return;
    }

    HTTPClient http;

    const char* testUrl = "http://yourIP:8000/1MB.bin"; // 1MB test file

    http.setTimeout(5000); // 5 seconds timeout

    if(!http.begin(testUrl)){
        downloadTestRunning = false;
        return;
    }

    unsigned long startTime = millis();
    int httpCode = http.GET();
    Serial.printf("[DOWNLOAD] HTTP code: %d\n", httpCode);
    Serial.printf("[DOWNLOAD] Error: %s\n",
            http.errorToString(httpCode).c_str());

    if (httpCode == HTTP_CODE_OK) {

        WiFiClient* stream = http.getStreamPtr();

        int contentLength = http.getSize();
        Serial.printf("[DOWNLOAD] Content length: %d\n", contentLength);

        uint8_t buffer[1024];  //downloading, create a 1 KB temporary buffer. The ESP32 reads incoming data in chunks instead of storing the entire file in RAM.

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

            if (contentLength > 0 &&
                downloadBytes >= (unsigned long)contentLength) {
                break;
            }
        }

        unsigned long elapsed = millis() - startTime; // calculating how long the download took time
        Serial.printf("[DOWNLOAD] Bytes received: %lu\n", downloadBytes);
        Serial.printf("[DOWNLOAD] Time elapsed: %lu ms\n", elapsed);

        if (downloadBytes > 0 && elapsed > 0 &&
            (contentLength <= 0 ||
             downloadBytes >= (unsigned long)contentLength)) {

            downloadSpeedMbps = (downloadBytes * 8.0) / elapsed / 1000.0; // formulta for calculating download speed in Mbps (approximatly)
            downloadTestValid = true;
        }
    }
    http.end();
    downloadTestRunning = false;
}

void setupWebServer(){
    // Homepage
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
            font-family: Arial, sans-serif;
            background: #080d16;
            color: #e5e7eb;
            min-height: 100vh;
        }

        header {
            padding: 24px 7%;
            border-bottom: 1px solid #1e293b;
            display: flex;
            justify-content: space-between;
            align-items: center;
        }

        .logo {
            font-size: 20px;
            font-weight: bold;
            letter-spacing: 2px;
        }

        .logo span {
            color: #22c55e;
        }

        .status {
            color: #22c55e;
            font-size: 13px;
        }

        main {
            max-width: 1100px;
            margin: 50px auto;
            padding: 0 25px;
        }

        .welcome {
            margin-bottom: 35px;
        }

        .welcome h1 {
            font-size: 32px;
            margin-bottom: 10px;
        }

        .welcome p {
            color: #94a3b8;
        }

        .section-title {
            margin-bottom: 18px;
            font-size: 17px;
        }

        .grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(220px, 1fr));
            gap: 18px;
        }

        .card {
            background: #111827;
            border: 1px solid #263449;
            border-radius: 12px;
            padding: 24px;
            transition: 0.2s;
        }

        .card:hover {
            border-color: #22c55e;
            transform: translateY(-3px);
        }

        .card-label {
            color: #94a3b8;
            font-size: 13px;
            margin-bottom: 15px;
        }

        .card-value {
            font-size: 25px;
            font-weight: bold;
        }

        .online {
            color: #22c55e;
        }

        .camera {
            margin-top: 35px;
        }

        .camera-preview {
            background: #111827;
            border: 1px dashed #334155;
            border-radius: 12px;
            min-height: 220px;
            display: flex;
            justify-content: center;
            align-items: center;
            color: #64748b;
            text-align: center;
            padding: 20px;
        }

        footer {
            text-align: center;
            padding: 35px;
            color: #64748b;
            font-size: 12px;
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
            </p>

        </section>

        <h2 class="section-title">System Overview</h2>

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

        <section class="camera">

            <h2 class="section-title">Camera Module</h2>

            <div class="camera-preview">

                <div>
                    <h3>CAMERA FEED</h3>
                    <br>
                    <p>Camera stream will appear here.</p>
                    <p>ESP32-S3 connection pending.</p>
                </div>

            </div>

        </section>

    </main>

    <footer>
        ESP ENGINEERING LAB | EMBEDDED SYSTEMS PROJECT
    </footer>

    <script>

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
                    data.rssi + ' dBm';

            } catch (error) {
                console.log('WiFi update failed');
            }

        }

        updateDashboard();
        setInterval(updateDashboard, 1000);

    </script>

</body>

</html>

    )rawliteral");
});

    //system status page
    server.on("/status", HTTP_GET, [](){
        String json = "{";
        json += "\"status\":\"online\",";
        json += "\"cpu_mhz\":" + String(getCpuFrequencyMhz()) + ",";
        json += "\"free_heap\":" + String(ESP.getFreeHeap());
        json += "}";
        server.send(200, "application/json", json);
    });

    //wifi diagnostics page
    server.on("/wifi", HTTP_GET, [](){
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

    server.on("/download-test", HTTP_GET, []() {

    runDownloadTest();

    String json = "{";
        json += "\"valid\":" + String(downloadTestValid ? "true" : "false") + ",";
        json += "\"speed_mbps\":" + String(downloadSpeedMbps, 2) + ",";
        json += "\"bytes\":" + String(downloadBytes);
        json += "}";

        server.send(200, "application/json", json); 
    });

    server.begin();

    Serial.println("HTTP SEREVER STARTED !");
    Serial.println("Open at: http://");
    Serial.println(WiFi.localIP());
}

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

    if(WiFi.status() == WL_CONNECTED){
        setupWebServer();
    }
}

void loop() {

    processSerial();
    server.handleClient();

    // Update WiFi metrics every second
    if (millis() - lastWiFiSample >= 1000) {
        lastWiFiSample = millis();
        updateWifiMetrics();
    }


    if (millis() - lastRefresh >= 1000) {
        lastRefresh = millis();
        showDashboard();
    }

}


/*


throughput formula = Mbps = (bytes * 8) / (time in seconds * 1,000,000)


| Component             | Status |
| ESP32-WROOM           | Working |
| OLED display          | Working |
| Wi-Fi connection      | Working |
| RSSI monitoring       | Working |
| HTTP server           | Working |
| Web dashboard         | Working |
| CPU monitoring        | Working |
| Heap monitoring       | Working |
| Download measurement  | Not implemented |
| Upload measurement    | Not implemented |
| Latency measurement   | Not implemented |
| Camera capture        | Previously working |
| Live streaming        | Pending   |


NETWORK LAB
    │
    ├── Wi-Fi scanner
    ├── IP information
    ├── signal strength
    └── network diagnostics
          ↓
CYBERSECURITY LAB
    │
    ├── device/network inventory
    ├── service diagnostics
    ├── packet/network telemetry
    └── defensive security experiments
          ↓
ESP ENGINEERING LAB
    │
    ├── OLED UI
    ├── buttons/input
    ├── sensors
    ├── camera
    └── modular applications



┌────────────────┐
│ ESP ENGINEERING│
│                │
│ CPU: 240 MHz   │
│ HEAP: 287 KB   │
│ PSRAM: 8 MB    │
│ WiFi: ON       │
│                │
│ [SYSTEM READY] │
└────────────────┘



#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_SDA 21
#define OLED_SCL 22

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Example 32x32 bitmap
const unsigned char globeBitmap[] PROGMEM = {
  0x00,0x00,0x00,0x00,
  0x00,0x7E,0x00,0x00,
  0x01,0xFF,0x80,0x00,
  0x03,0xC3,0xC0,0x00,
  0x07,0x81,0xE0,0x00,
  0x0F,0x00,0xF0,0x00,
  0x1E,0x00,0x78,0x00,
  0x3C,0x00,0x3C,0x00,
  0x78,0x00,0x1E,0x00,
  0x70,0x00,0x0E,0x00,
  0x60,0x00,0x06,0x00,
  0x60,0x00,0x06,0x00,
  0x60,0x00,0x06,0x00,
  0x70,0x00,0x0E,0x00,
  0x78,0x00,0x1E,0x00,
  0x3C,0x00,0x3C,0x00,
  0x1E,0x00,0x78,0x00,
  0x0F,0x00,0xF0,0x00,
  0x07,0x81,0xE0,0x00,
  0x03,0xC3,0xC0,0x00,
  0x01,0xFF,0x80,0x00,
  0x00,0x7E,0x00,0x00
};

void setup() {
  Serial.begin(115200);

  Wire.begin(OLED_SDA, OLED_SCL);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED NOT FOUND!");
    while (true) delay(1000);
  }

  display.clearDisplay();

  // Draw the mini picture in the center
  display.drawBitmap(
    32, 11,          // X, Y position
    globeBitmap,
    80, 54,          // width, height
    SSD1306_WHITE
  );

  display.display();
}

void loop() {
}


*/