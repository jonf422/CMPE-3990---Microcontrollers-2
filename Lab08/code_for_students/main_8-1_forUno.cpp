/* Dr. Tony Barsic
 * University of Vermont
 * Department of Electrical Engineering
 * CMPE 3990: Microcontrollers 2
 * 9 November 2026
 * Lab 8, Task 1 (Uno side): the purpose of this script is to send a 2-bit code
 * to the Pico W over two plain wires, through a 2N7000 level shifter.
 * Each click of the rotary encoder steps the code: 0 -> 1 -> 2 -> 3 -> 0 ...
 *   code 0 = binary 00 = off
 *   code 1 = binary 01 = red
 *   code 2 = binary 10 = green
 *   code 3 = binary 11 = blue
 *
 * The hardware setup is an Arduino Uno on a half-size breadboard with a
 * rotary encoder (KY-040 style):
 *   Encoder CLK -> D2, DT -> D3, + -> 5V, GND -> GND
 * and a 4-wire ribbon to the Pico board, in Qwiic order:
 *   GND, 5V, A4 (bit 0), A5 (bit 1)   (Why A4 and A5? You'll find out in Task 2.)
 * Scope marker (no wiring needed): D8 is normally HIGH, LOW while sendCode() runs.
 *
 * Code written by Claude (Anthropic), with concepts developed in collaboration
 * with the human author (Tony Barsic).
 */

#include <Arduino.h>

// INIT ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
// --- PINS ---
const int ENC_A = 2;        // encoder CLK (an interrupt pin)
const int ENC_B = 3;        // encoder DT  (an interrupt pin)
const int DATA0 = A4;       // data wire for bit 0
const int DATA1 = A5;       // data wire for bit 1
const int PIN_SCOPE = 8;    // scope marker

// --- ENCODER: lookup table and counters ---
// Index = (previous A,B reading) * 4 + (current A,B reading), 0..15.
// Each entry says what that change means: +1 = a step clockwise,
// -1 = a step counterclockwise, 0 = no change (or a bounce).
const int8_t QDEC[16] = { 0, -1,  1,  0,
                          1,  0,  0, -1,
                         -1,  0,  0,  1,
                          0,  1, -1,  0 };
const int STEPS_PER_CLICK = 4;   // a KY-040 makes 4 steps per click (try 2 if yours skips)
volatile int encSteps = 0;       // running count of steps (changed by the interrupt)
volatile byte encState = 0;      // previous and current A,B readings

// --- BITS: the code we send ---
byte code = 0;                                       // 0..3
const char* NAMES[4] = {"off", "red", "green", "blue"};

// FUNCTIONS ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
// --- ENCODER: runs automatically every time CLK or DT changes ---
void encoderISR() {
  byte ab = (digitalRead(ENC_A) << 1) | digitalRead(ENC_B);  // current reading: 2*A + B
  encState = ((encState << 2) | ab) & 0x0F;                  // keep previous + current
  encSteps += QDEC[encState];                                // +1, -1, or 0
}

// --- Send one 2-bit code to the Pico ---
void sendCode(byte c) {
  // --- SCOPE: marker LOW at the start ---
  digitalWrite(PIN_SCOPE, LOW);

  // --- BITS: split the code into two bits and put each on its own wire ---
  digitalWrite(DATA0, c & 1);           // bit 0: keep only the lowest bit
  digitalWrite(DATA1, (c >> 1) & 1);    // bit 1: shift it down, then keep only it

  // --- SERIAL: report what we sent, e.g. "code = 10 (green)" ---
  Serial.print("code = ");
  Serial.print((c >> 1) & 1);           // bit 1 first, so it reads like normal binary
  Serial.print(c & 1);
  Serial.print(" (");
  Serial.print(NAMES[c]);
  Serial.println(")");

  // --- SCOPE: marker HIGH at the end (pulse width = time spent in sendCode) ---
  digitalWrite(PIN_SCOPE, HIGH);
}

// SETUP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void setup() {
  // --- SERIAL ---
  Serial.begin(115200);
  Serial.println("===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===");
  Serial.println("Lab 8 Task 1: turn the encoder to step through the 2-bit codes");

  // --- BITS: the two data wires are outputs ---
  pinMode(DATA0, OUTPUT);
  pinMode(DATA1, OUTPUT);

  // --- SCOPE: the marker idles HIGH ---
  pinMode(PIN_SCOPE, OUTPUT);
  digitalWrite(PIN_SCOPE, HIGH);

  // --- ENCODER: inputs, first reading, and interrupts on both pins ---
  pinMode(ENC_A, INPUT_PULLUP);
  pinMode(ENC_B, INPUT_PULLUP);
  encState = (digitalRead(ENC_A) << 1) | digitalRead(ENC_B);
  attachInterrupt(digitalPinToInterrupt(ENC_A), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENC_B), encoderISR, CHANGE);

  sendCode(code);                       // start with "off"
}

// LOOP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void loop() {
  static int lastClick = 0;             // step count at the last full click

  // --- ENCODER: copy the step count (pause interrupts so it can't change mid-copy) ---
  noInterrupts();
  int steps = encSteps;
  interrupts();

  // --- ENCODER: a full click clockwise? step the code up ---
  if (steps - lastClick >= STEPS_PER_CLICK) {
    lastClick += STEPS_PER_CLICK;
    code = (code + 1) % 4;              // 0 -> 1 -> 2 -> 3 -> 0
    sendCode(code);
  }

  // --- ENCODER: a full click counterclockwise? step the code down ---
  if (lastClick - steps >= STEPS_PER_CLICK) {
    lastClick -= STEPS_PER_CLICK;
    code = (code + 3) % 4;              // same as -1, wrapping: 0 -> 3 -> 2 -> 1 -> 0
    sendCode(code);
  }
}

// ===+=== ===+=== ===+=== ===+=== ===+=== END OF SKETCH ===+=== ===+=== ===+=== ===+=== ===+===
// ===+=== ===+=== ===+=== ===+=== ===+=== END OF SKETCH ===+=== ===+=== ===+=== ===+=== ===+===
// ===+=== ===+=== ===+=== ===+=== ===+=== END OF SKETCH ===+=== ===+=== ===+=== ===+=== ===+===
