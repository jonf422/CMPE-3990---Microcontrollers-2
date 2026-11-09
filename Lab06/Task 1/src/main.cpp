#include <Arduino.h>
#include <Servo.h>

#define POT_PIN   A1  // potentiometer wiper (pad "0" / A2 on Trinket M0)
#define SERVO_PIN 1   // servo signal

#define NUM_SAMPLES 16  // readings averaged per loop
#define DEADBAND    2   // degrees of change required before moving the servo

Servo servo;
int lastAngle = -1;

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  servo.attach(SERVO_PIN);
}

void loop() {
  uint32_t sum = 0;
  for (int i = 0; i < NUM_SAMPLES; i++) {
    sum += analogRead(POT_PIN);
  }
  uint16_t pot = sum / NUM_SAMPLES;            // 0-4095

  int angle = 180*((float)pot/4095);       // 0-180 degrees
  if (lastAngle < 0 || abs(angle - lastAngle) >= DEADBAND) {
    servo.write(angle);
    lastAngle = angle;
  }

  Serial.printf("%d,%d\n", pot, angle);
  delay(20);  // one servo PWM period
}
