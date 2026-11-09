// Trinket M0 - BLE LED demo (HM-10 is the GATT server / peripheral)
// HM-10 on Serial1 (D3 = RX, D4 = TX).
// Lights the built-in red LED (pin 13) while the ESP32's button is held.
// Code written by Claude.

#include <Arduino.h>

const int LED_PIN = 13;   // built-in red LED, no wiring needed

void setup() {
  Serial1.begin(9600);       // HM-10 default baud rate
  Serial1.setTimeout(100);
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  if (Serial1.available()) {
    // The controller sends one value per line: "1\n" or "0\n"
    String line = Serial1.readStringUntil('\n');
    line.trim();

    if (line.length() > 0) {
      int value = line.toInt();
      digitalWrite(LED_PIN, value == 1 ? HIGH : LOW);
    }
  }
}
