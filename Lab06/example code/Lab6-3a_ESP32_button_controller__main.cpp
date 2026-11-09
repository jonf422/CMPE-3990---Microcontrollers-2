// ESP32 (original) - BLE button demo (GATT client / central)
// Sends "1\n" when the button is pressed and "0\n" when it is released.
// Uses the dev board's BOOT button on GPIO 0, so no wiring is needed.
// Code written by Claude.

#include <Arduino.h>
#include <BLEDevice.h>

// Your HM-10's address (from AT+ADDR?), lowercase with colons
#define HM10_ADDRESS "84:c6:92:e2:e4:ee"

const int BUTTON_PIN = 0;   // BOOT button; reads LOW when pressed

BLERemoteCharacteristic* characteristic = nullptr;
int lastState = -1;         // -1 = nothing sent yet

void sendValue(int value) {
  String message = String(value) + "\n";
  characteristic->writeValue((uint8_t*)message.c_str(), message.length());
  Serial.print("Sent: ");
  Serial.print(message);
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  BLEDevice::init("");
  BLEClient& client = *BLEDevice::createClient();

  if (!client.connect(BLEAddress(HM10_ADDRESS))) {
    Serial.println("Could not connect to HM-10");
    return;
  }

  BLERemoteService* service = client.getService(BLEUUID("FFE0"));
  if (service == nullptr) {
    Serial.println("FFE0 service not found");
    return;
  }

  characteristic = service->getCharacteristic(BLEUUID("FFE1"));
  if (characteristic == nullptr) {
    Serial.println("FFE1 characteristic not found");
    return;
  }

  Serial.println("Connected to HM-10");
}

void loop() {
  if (characteristic == nullptr) {
    delay(1000);
    return;
  }

  int pressed = (digitalRead(BUTTON_PIN) == LOW) ? 1 : 0;

  // Only send when the button changes, not on every loop
  if (pressed != lastState) {
    sendValue(pressed);
    lastState = pressed;
  }

  delay(20);
}