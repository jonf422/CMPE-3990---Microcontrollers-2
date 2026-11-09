// Reads potentiometer value, scales to (0,180), and sends to HM-10 via BLE when the value changes

#include <Arduino.h>
#include <BLEDevice.h>

// Your HM-10's address (from AT+ADDR?), lowercase with colons
#define HM10_ADDRESS "84:c6:92:e2:e1:cf"
#define POT_PIN       33   //Analog Potentiometer Pin

BLERemoteCharacteristic* characteristic = nullptr;
int last_pot = -1;         // -1 = nothing sent yet

void sendValue(int value) {
  String message = String(value) + "\n";
  characteristic->writeValue((uint8_t*)message.c_str(), message.length());
  Serial.print("Sent: ");
  Serial.print(message);
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(8); // Set ADC resolution to 8 bits (0-255)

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

  int pot_val = analogRead(POT_PIN);
  if (pot_val != last_pot) {
     int servo_deg = map(pot_val, 0, 255, 0, 180); //scale to (0,180)
    sendValue(servo_deg);
    last_pot = pot_val;
    Serial.printf("Potentiometer: %d, Servo Degrees: %d\n", pot_val, servo_deg);
  }

  delay(50);
}