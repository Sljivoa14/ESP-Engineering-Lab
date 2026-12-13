#include <secrets.h>
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>

#include <WebServer.h>

WebServer server(80);

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define OLED_SDA 21
#define OLED_SCL 22

bool backendOnline = false;
bool cameraOnline = false;
bool wifiConnected = false;

unsigned long lastRefresh = 0;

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
    if (WiFi.status() == WL_CONNECTED) {
        display.print("ONLINE ");
        display.print(WiFi.RSSI()); //Received Signal Strength Indicator
        display.println("dBm");
    } else {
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

void setupWebServer(){
    // Homepage
    server.on("/", HTTP_GET, []() {
        server.send(200, "text/html",
            "<html>"
            "<head><title>ESP Engineering Lab</title></head>"
            "<body>"
            "<h1>ESP ENGINEERING LAB</h1>"
            "<h2>ESP32 is ONLINE!</h2>"
            "<p>HTTP server working successfully.</p>"
            "<a href='/status'>System Status</a><br>"
            "<a href='/wifi'>WiFi Diagnostics</a>"
            "</body>"
            "</html>"
        );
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
        json += "\"connected\":true,";
        json += "\"ip\":\"" + WiFi.localIP().toString() + "\",";
        json += "\"rssi\":" + String(WiFi.RSSI());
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

    if(WiFi.status() == WL_CONNECTED){
        setupWebServer();
    }
}

void loop() {
    processSerial();

    server.handleClient();

    if (millis() - lastRefresh >= 1000) {
        lastRefresh = millis();
        showDashboard();
    }
}

/*




A NEW FILE STRUCTRE:
│
├── ESP-Engineering-Lab-WROOM/
│   ├── platformio.ini
│   └── src/
│       └── main.cpp
│
└── ESP-Engineering-Lab-Camera/
    ├── platformio.ini
    └── src/
        └── main.cpp     <-    FRAME CAPTURE WORKS !!!
                                NEXT PART: CONECTNING THE ESPWROOM WITH THE ESP32S3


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
│ WiFi: OFF      │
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