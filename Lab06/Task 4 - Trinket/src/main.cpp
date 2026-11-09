// reads servo angle from hm10 serial and sets servo accordingly 

#include <Arduino.h>
#include <Servo.h>

#define SERVO_PIN 1   // servo signal
#define NUM_SAMPLES 16  // readings averaged per loop
#define DEADBAND    2   // degrees of change required before moving the servo


Servo servo;

void setup() {
  Serial1.begin(9600);       // HM-10 default baud rate
  Serial1.setTimeout(100);
  servo.attach(SERVO_PIN);
}

void loop() {
  if (Serial1.available()) {
    // The controller sends one value per line: "1\n" or "0\n"
    String line = Serial1.readStringUntil('\n');
    line.trim();

    if (line.length() > 0) {
      int value = line.toInt();
      servo.write(value);
    }
  }
}
