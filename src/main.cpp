#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ESPDashboardPlus.h>
#include "dashboard_html.h"
#include <FastLED.h>

AsyncWebServer server(80);
ESPDashboardPlus dashboard("Waveshare ESP32-S3-Zero");

const char* ssid = "<YOUR_SSID>";
const char* password = "<YOUR_PASSWORD>";

// Global state variables for LED control
CRGB led[1];
bool ledEnabled = false;
int brightness = 100;
String currentColor = "#00D4AA";
String softwareVersion = "1.0.0";

void updateLED() {
    if (!ledEnabled) {
        // Turn off LED
        led[0] = CRGB::Black;
        // Apply changes
        FastLED.show();
        return;
    }
    // Parse hex color string 
    long rgb = strtol(currentColor.substring(1).c_str(), NULL, 16);
    // first two (MSB) are red, middle two green, last two blue
    // also apply brightness 
    int r = ((rgb >> 16) & 0xFF) * brightness / 100;
    int g = ((rgb >> 8) & 0xFF) * brightness / 100;
    int b = (rgb & 0xFF) * brightness / 100;

    // Set LED color
    led[0] = CRGB(r, g, b);
    // Apply changes
    FastLED.show();
}

void setup() {
    Serial.begin(115200);
    // Initialize onboard WS2812B LED pin (GPIO 21) and apply some color correction
    FastLED.addLeds<WS2812, 21>(led, 1).setCorrection(TypicalPixelString); 
    
    // Connect to WiFi
    WiFi.begin(ssid, password);
    Serial.print("Connecting to WiFi");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println();
    Serial.print("Connected! IP: ");
    Serial.println(WiFi.localIP());
    
    // Initialize dashboard with PROGMEM HTML
    // Parameters: server, htmlData, htmlSize, enableOTA, enableConsole
    dashboard.begin(&server, DASHBOARD_HTML_DATA, DASHBOARD_HTML_SIZE, true, true);
    
    // Set dashboard title and subtitle (displayed in browser)
    dashboard.setTitle("Waveshare ESP32-S3-Zero", "Control Onboard LED");
    
    // Set firmware version info (displayed in OTA tab)
    dashboard.setVersionInfo(softwareVersion, "Never");
    
    // Set global command handler (for Console tab input)
    dashboard.onCommand([](const String& command) {
        Serial.printf("Console command received: %s\n", command.c_str());
        // Handle commands from the Console tab
        if (command == "help") {
            dashboard.logInfo("Available commands: help, status, reboot, version");
        } else if (command == "status") {
            dashboard.logInfo("System OK!\nCurrent uptime: " + String(millis() / 1000) + " seconds.\nCurrent LED-Color: " + currentColor);
        } else if (command == "version") {
            dashboard.logInfo("ESP-DashboardPlus sample application.\nVersion: " + softwareVersion);
        } else if (command == "reboot") {
            dashboard.logWarning("Rebooting in 3 seconds...");
            ESP.restart();
        } else {
            dashboard.logWarning("Unknown command: " + command);
        }
    });
    

    // add a toggle switch to the dashboard to enable/disable the led
    ToggleCard* ledToggle = dashboard.addToggleCard("led-toggle", "LED Control", "Onboard LED", ledEnabled);
    ledToggle->onChange = [](bool value) {
        // set the ledEnabled to the new value
        ledEnabled = value;
        // log the new state to console
        dashboard.logInfo(String("LED turned ") + (value ? "ON" : "OFF"));
        // update the led
        updateLED();
    };
    
    // add a slider to the dashboard to control the brightness of the led
    SliderCard* brightnessSlider = dashboard.addSliderCard("brightness", "LED Brightness", 0, 100, 5, "%");
    brightnessSlider->setValue(brightness);
    brightnessSlider->onChange = [](int value) {
        // set the brightness to the new value
        brightness = value;
        // log the new brightness to console
        dashboard.logInfo("Brightness set to " + String(value) + "%");
        // update the led
        updateLED();
    };
    
    // add a color picker to the dashboard to select the led color
    ColorPickerCard* colorPicker = dashboard.addColorPickerCard("led-color", "LED Color", currentColor);
    colorPicker->onChange = [](const String& color) {
        // set the current color to the one just selected by the user
        currentColor = color;
        // log the new color to console
        dashboard.logInfo("Selected color: " + color);
        // update the led
        updateLED();
    };
    
    // add a button with link to the documentation to the dashboard
    LinkCard* docsLink = dashboard.addLinkCard("docs", "Documentation", "View Docs", "https://aaronbeckmann.github.io/ESP-DashboardPlus/");
    docsLink->setVariant(CardVariant::INFO);
    
    // add a button with link to the github repo to the dashboard
    LinkCard* githubLink = dashboard.addLinkCard("github", "Source Code", "GitHub", "https://github.com/aaronbeckmann/ESP-DashboardPlus");
    githubLink->setTarget("_blank");
    
    // Log some initial messages
    dashboard.logInfo("ESP-DashboardPlus initialized successfully");
    dashboard.logDebug("WebSocket server started on port 80");
    
    // Start server
    server.begin();
    Serial.println("ESP-DashboardPlus ready!");
    Serial.printf("Open http://%s in your browser\n", WiFi.localIP().toString().c_str());
}

void loop() {
    // Process WebSocket events
    dashboard.loop();
}