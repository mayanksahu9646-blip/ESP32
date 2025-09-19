#include <Arduino.h>
#include <WiFiMulti.h>
#include "FS.h"
#include "LittleFS.h"

#define WIFI_SSID "Vivo Y16"
#define WIFI_PASSWORD "9425546748"

WiFiMulti wifiMulti;

// Pins
const int soilPin = 34;    // Soil moisture sensor (analog)
const int pumpPin = 26;    // Relay module
const int threshold = 30;  // % threshold for pump ON (adjust as needed)

// Use LittleFS
#define STORAGE LittleFS
const char *logFile = "/farming_log.txt";

// Setup
void setup() {
  Serial.begin(115200);

  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(soilPin, INPUT);
  pinMode(pumpPin, OUTPUT);
  digitalWrite(pumpPin, LOW);

  // Init LittleFS
  if (!STORAGE.begin(true)) {
    Serial.println("❌ LittleFS Mount Failed");
    return;
  }
  Serial.println("✅ LittleFS Mounted");

  // Connect WiFi
  wifiMulti.addAP(WIFI_SSID, WIFI_PASSWORD);
  while (wifiMulti.run() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Connected to WiFi");
  Serial.print("📡 ESP32 IP Address: ");
  Serial.println(WiFi.localIP());

  // Create/append log file
  File file = STORAGE.open(logFile, FILE_APPEND);
  if (file) {
    file.println("---- Farming Log Started ----");
    file.close();
  }
}

// Function to log + print
void logData(int moisturePercent, bool pumpState) {
  String entry = "Moisture: " + String(moisturePercent) + "%" +
                 " | Pump: " + (pumpState ? "ON" : "OFF") +
                 " | Time(ms): " + String(millis());

  // Print to Serial
  Serial.println(entry);

  // Save to LittleFS
  File file = STORAGE.open(logFile, FILE_APPEND);
  if (file) {
    file.println(entry);
    file.close();
  } else {
    Serial.println("❌ Failed to write to file");
  }
}

// Loop
void loop() {
  digitalWrite(LED_BUILTIN, WiFi.status() == WL_CONNECTED);

  int rawValue = analogRead(soilPin);
  int moisturePercent = map(rawValue, 4095, 0, 0, 100); // Convert to %

  bool pumpState;
  if (moisturePercent < threshold) {
    digitalWrite(pumpPin, HIGH);
    pumpState = true;
  } else {
    digitalWrite(pumpPin, LOW);
    pumpState = false;
  }

  // Log + print
  logData(moisturePercent, pumpState);

  delay(5000); // every 5 sec
}
