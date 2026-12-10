/* Dr. Tony Barsic
 * University of Vermont
 * Department of Electrical Engineering
 * CMPE 3990: Microcontrollers 2
 * 8 November 2026
 * Lab 8, Task 2 (Uno side, I2C controller): the purpose of this script is to
 * send colors to the Pico W over I2C, using the SAME two wires as Task 1.
 * The rotary encoder steps through 33 colors, crossfading red -> green -> blue;
 * each click sends the new R, G, B values to the Pico's three registers.
 *
 * The Pico's registers: RED = 0x00, GREEN = 0x01, BLUE = 0x02 (address 0x30)
 *
 * The hardware setup is unchanged from Task 1: an Arduino Uno on a half-size
 * breadboard with a rotary encoder (KY-040 style):
 *   Encoder CLK -> D2 (interrupt), DT -> D3 (interrupt), + -> 5V, GND -> GND
 * and a 4-wire ribbon to the Pico board, in Qwiic order:
 *   GND, 5V, A4 (SDA), A5 (SCL)   <- now you know why A4 and A5!
 * Scope marker (no wiring needed):
 *   D8: normally HIGH; LOW while the I2C message is sent
 *       (trigger the scope on its falling edge to catch the I2C traffic)
 *
 * Code written by Claude (Anthropic), with concepts developed in collaboration
 * with the human author (Tony Barsic).
 */

#include <Arduino.h>
#include <Wire.h>

// INIT ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
const uint8_t PICO_ADDR = 0x30;   // the Pico's I2C address
const uint8_t REG_RED   = 0x00;   // first register (GREEN = 0x01, BLUE = 0x02 follow it)

const uint8_t ENC_A = 2;          // CLK (interrupt pin)
const uint8_t ENC_B = 3;          // DT  (interrupt pin)
const uint8_t PIN_SCOPE = 8;      // scope marker: idles HIGH, LOW during I2C
const uint8_t PIN_LED = 13;     // built-in LED

// Rotary encoder (same as Task 1)
const int8_t STEPS_PER_DETENT = 4;
const int8_t QDEC[16] = { 0, -1,  1,  0,
                          1,  0,  0, -1,
                         -1,  0,  0,  1,
                          0,  1, -1,  0 };
volatile int16_t encSteps = 0;
volatile uint8_t encState = 0;

const uint8_t FADE_MAX = 32;      // color positions 0..32 = 33 colors
uint8_t pos = 0;                  // start at red

struct RGB { uint8_t r, g, b; };

// FUNCTIONS ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void encoderISR() {
  uint8_t ab = (digitalRead(ENC_A) << 1) | digitalRead(ENC_B); // same as 2*A + B
  encState = ((encState << 2) | ab) & 0x0F;                    // previous AB, current AB
  encSteps += QDEC[encState];                                  // +1, -1, or 0
}

// Color fade: position 0..32 -> R, G, B.
// Two linear crossfades of 16 steps each (2 x 16 = 32 intervals, + 1 = 33 positions).
// As one channel rises the other falls, so their sum stays about 255:
//   pos  0 = red      (255,   0,   0)
//   pos  8 = yellow   (127, 127,   0)   halfway from red to green
//   pos 16 = green    (  0, 255,   0)
//   pos 24 = cyan     (  0, 127, 127)   halfway from green to blue
//   pos 32 = blue     (  0,   0, 255)
RGB fadeColor(uint8_t p) {
  if (p > FADE_MAX) p = FADE_MAX;
  if (p <= 16) {                                   // red -> green
    uint8_t g = (p * 255) / 16;                    // rises 0 -> 255
    uint8_t r = ((16 - p) * 255) / 16;             // falls 255 -> 0
    return {r, g, 0};
  } else {                                         // green -> blue
    uint8_t k = p - 16;                            // 1..16 into this half
    uint8_t b = (k * 255) / 16;                    // rises
    uint8_t g = ((16 - k) * 255) / 16;             // falls
    return {0, g, b};
  }
}

// Send one I2C message: [register number, R, G, B]
// On the wire: Start, address+Write, 0x00, R, G, B, Stop
void sendColor(uint8_t p) {
  RGB c = fadeColor(p);

  digitalWrite(PIN_SCOPE, LOW);        // scope marker: I2C starts
  digitalWrite(PIN_LED, HIGH);         // turn on the built-in LED
  Wire.beginTransmission(PICO_ADDR);   // who we're talking to
  Wire.write(REG_RED);                 // which register to start at
  Wire.write(c.r);                     // -> register 0x00 (RED)
  Wire.write(c.g);                     // -> register 0x01 (GREEN)
  Wire.write(c.b);                     // -> register 0x02 (BLUE)
  Wire.endTransmission();              // the bytes actually go out on the wire here
  digitalWrite(PIN_SCOPE, HIGH);       // scope marker: I2C done
  digitalWrite(PIN_LED, LOW);          // turn off the built-in LED

  char buf[48];
  snprintf(buf, sizeof(buf), "pos %2u/%u  RGB (%3u,%3u,%3u)", p, FADE_MAX, c.r, c.g, c.b);
  Serial.println(buf);
}

// SETUP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void setup() {
  Serial.begin(115200);
  pinMode(PIN_SCOPE, OUTPUT);
  digitalWrite(PIN_SCOPE, HIGH);       // marker idles HIGH
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);          // built-in LED starts off

  Wire.begin();                        // join the I2C bus as the controller (takes over A4, A5)

  pinMode(ENC_A, INPUT_PULLUP);
  pinMode(ENC_B, INPUT_PULLUP);
  encState = (digitalRead(ENC_A) << 1) | digitalRead(ENC_B);
  attachInterrupt(digitalPinToInterrupt(ENC_A), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENC_B), encoderISR, CHANGE);

  Serial.println("===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===");
  Serial.println("Lab 8 Task 2: turn the encoder to fade red -> green -> blue over I2C");
  sendColor(pos);
}

// LOOP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void loop() {
  static int16_t anchor = 0;   // encoder count at the last click

  noInterrupts();              // copy the ISR's count in one piece
  int16_t steps = encSteps;
  interrupts();

  if (steps - anchor >= STEPS_PER_DETENT) {        // one click clockwise
    anchor += STEPS_PER_DETENT;
    if (pos < FADE_MAX) { pos++; sendColor(pos); } // stop at blue
  } else if (anchor - steps >= STEPS_PER_DETENT) { // one click counterclockwise
    anchor -= STEPS_PER_DETENT;
    if (pos > 0) { pos--; sendColor(pos); }        // stop at red
  }
}

// ===+=== ===+=== ===+=== ===+=== ===+=== END OF SKETCH ===+=== ===+=== ===+=== ===+=== ===+===
// ===+=== ===+=== ===+=== ===+=== ===+=== END OF SKETCH ===+=== ===+=== ===+=== ===+=== ===+===
// ===+=== ===+=== ===+=== ===+=== ===+=== END OF SKETCH ===+=== ===+=== ===+=== ===+=== ===+===
