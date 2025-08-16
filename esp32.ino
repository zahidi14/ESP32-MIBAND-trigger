#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <BLEUtils.h>
#include <esp_sleep.h>

#define LED_PIN 21
#define LED_BUILTIN 8  // Built-in LED (if connected)
#define BUZZER_PIN 3
#define BUTTON_PIN 4

const char* targetMacAddress = "e6:d8:f2:92:f5:aa"; // Replace with your target MAC address
bool scanning = false;

BLEScan* pBLEScan;

void beep(int times, int duration = 100) {
  for (int i = 0; i < times; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(duration);
    digitalWrite(BUZZER_PIN, LOW);
    delay(duration);
  }
}
void blink(int times, int duration = 300) {
  for (int i = 0; i < times; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(duration);
    digitalWrite(LED_PIN, LOW);
    delay(duration);
  }
}

class MyAdvertisedDeviceCallbacks : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice advertisedDevice) {
    String foundAddress = advertisedDevice.getAddress().toString();
    Serial.printf("Found Device: %s \n", foundAddress.c_str());

    if (foundAddress.equalsIgnoreCase(targetMacAddress)) {
      Serial.println("Target device found!");

      // Stop scanning immediately
      pBLEScan->stop();

      // Indicate found with LED
      digitalWrite(LED_BUILTIN, HIGH);
      delay(1200);

      // Blink before sleep
      blink(2);

      // Make sure LED ends in a known state (off)
      digitalWrite(LED_BUILTIN, LOW);

      // Disable all wakeup sources → only reset/power cycle wakes
      esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);

      // Enter deep sleep permanently
      esp_deep_sleep_start();
    }
  }
};



void startScan() {
  scanning = true;
  beep(2); // Beep twice when starting scan
  digitalWrite(LED_PIN, LOW); // Turn off LED during scanning
  Serial.println("Starting BLE scan...");

  BLEScanResults* pFoundDevices = pBLEScan->start(10, false); // Scan for 10 seconds
  pBLEScan->clearResults(); // Clear cache
  scanning = false;

  digitalWrite(LED_PIN, HIGH); // LED on when scan stops
  Serial.println("Scan completed.");
}

void setup() {
  Serial.begin(115200);
  delay(500); // Ensure Serial connection after deep sleep

  Serial.println("\nESP32-C3 Initialized");

 
  pinMode(LED_PIN, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  digitalWrite(LED_PIN, HIGH); // ESP32 standby
  digitalWrite(LED_BUILTIN, LOW);

  BLEDevice::init("ESP32-C3 Scanner");
  pBLEScan = BLEDevice::getScan();
  pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
  pBLEScan->setActiveScan(false); // Passive scan for stability
  pBLEScan->setInterval(100);
  pBLEScan->setWindow(99);
}

void loop() {
  static bool lastButtonState = HIGH;
  bool buttonState = digitalRead(BUTTON_PIN);

  if (buttonState == LOW && lastButtonState == HIGH && !scanning) {
    delay(50); // Debounce
    if (digitalRead(BUTTON_PIN) == LOW) { // Confirm still pressed
      startScan();
    }
  }
  lastButtonState = buttonState;

  delay(10); // Small loop delay
}
