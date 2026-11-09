// Trinket M0 - receives commands from the ESP32 web controller via the HM-10
// HM-10 on Serial1 (D3 = RX, D4 = TX).
//
// Messages received, one per line:
//   "L0" / "L1"   -> built-in red LED off / on
//   "S<deg>"      -> servo angle 0-180, e.g. "S90"

#include <Arduino.h>
#include <Servo.h>

#define SERVO_PIN 1    // servo signal
#define LED_PIN   13   // built-in LED

Servo servo;

void setup() {
  Serial1.begin(9600);       // HM-10 default baud rate
  Serial1.setTimeout(100);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  servo.attach(SERVO_PIN);
  servo.write(90);           // matches the ESP32's initial slider value
}

void loop() {
  if (Serial1.available()) {
    String line = Serial1.readStringUntil('\n');
    line.trim();

    if (line.length() < 2) return;

    char type = line.charAt(0);
    int value = line.substring(1).toInt();

    if (type == 'L') {
      digitalWrite(LED_PIN, value == 1 ? HIGH : LOW);
    } 
    else if (type == 'S') {
      servo.write(constrain(value, 0, 180));
    }
  }
}
