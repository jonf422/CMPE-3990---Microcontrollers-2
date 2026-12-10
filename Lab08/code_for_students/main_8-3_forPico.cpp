/* Dr. Tony Barsic
 * University of Vermont
 * Department of Electrical Engineering
 * CMPE 3990: Microcontrollers 2
 * 11 November 2026
 * Lab 8, Task 3 (Pico W side, I2C peripheral): the purpose of this script is to
 * make the Pico W a "smart" temperature sensor on the I2C bus, like a real
 * temperature chip. It reads a thermistor, converts the reading to degrees C,
 * and answers the Uno whenever the Uno asks.
 *
 * READING THE TEMPERATURE (what the Uno does):
 *   Ask for 2 bytes from address 0x30 (no register number needed).
 *   The Pico replies with the temperature in TENTHS of a degree C, as a signed
 *   16-bit number, HIGH byte first.  Example: 21.5 C -> 215 -> bytes 0x00, 0xD7
 * This version only answers reads. (Want the RGB LED back for the free task?
 * Add your own Task 2 receive code to this sketch.)
 *
 * The hardware setup is the Task 2 board, plus a thermistor voltage divider:
 *   3V3 OUT, pin 36 -> 10k NTC thermistor -> GP26 (ADC0, pin 31) -> 10k resistor -> GND
 *   (Thermistor on the HIGH side: warmer -> lower thermistor resistance -> higher voltage.)
 *   GP4,  pin 6  = SDA  <- shifter channel 0 (3.3 V side, pull-up to 3V3)
 *   GP5,  pin 7  = SCL  <- shifter channel 1 (3.3 V side, pull-up to 3V3)
 *   GP16, pin 21 -> 220 ohm -> red
 *   GP17, pin 22 -> 1k ohm  -> green
 *   GP18, pin 24 -> 220 ohm -> blue
 *   RGB LED common cathode -> GND
 *   3V3 OUT, pin 36 -> 2N7000 gates and the 3.3 V-side pull-ups
 *   VSYS, pin 39 <- ribbon 5V through a 1N5818 Schottky (stripe toward VSYS)
 * Leave the RGB LED from Tasks 1-2 wired up: it flashes R, G, B at startup as a
 * self-test, then stays off (this version only reports temperature).
 *
 * Code written by Claude (Anthropic), with concepts developed in collaboration
 * with the human author (Tony Barsic).
 */

#include <Arduino.h>
#include <Wire.h>
#include <math.h>

// INIT ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
// --- I2C ---
const uint8_t MY_ADDR = 0x30;     // our I2C address
const uint8_t PIN_SDA = 4;        // GP4
const uint8_t PIN_SCL = 5;        // GP5

// --- LEDs: used only for the startup self-test ---
const uint8_t LED_R = 16;         // GP16
const uint8_t LED_G = 17;         // GP17
const uint8_t LED_B = 18;         // GP18

// --- THERMISTOR ---
const uint8_t PIN_THERM = 26;     // GP26 = ADC0 (pin 31)
const float R_FIXED  = 10000.0;   // fixed resistor on the low side, ohms
const float THERM_R0 = 10000.0;   // thermistor resistance at 25 C, ohms
const float THERM_B  = 3950.0;    // thermistor B value (3950 is common; check your part)
const float ADC_MAX  = 4095.0;    // 12-bit ADC: readings 0..4095
volatile int16_t tempX10 = 0;     // latest temperature in tenths of a degree C (what we send)

// FUNCTIONS ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
// --- I2C: runs automatically when the Uno READS from us ---
// Reply with the temperature: 2 bytes, high byte first.
// (While this runs, the Pico holds SCL low to make the Uno wait: clock stretching!)
void requestEvent() {
  int16_t t = tempX10;                   // copy it once, so both bytes come from the same value
  Wire.write((uint8_t)(t >> 8));         // high byte
  Wire.write((uint8_t)(t & 0xFF));       // low byte
}

// --- THERMISTOR: read the divider and convert to degrees C ---
float readTemperatureC() {
  // Average 16 readings (the RP2040's ADC is a bit noisy)
  long sum = 0;
  for (int i = 0; i < 16; i++) sum += analogRead(PIN_THERM);
  float adc = sum / 16.0;
  if (adc < 1) adc = 1;                  // avoid dividing by zero below

  // Divider: 3V3 -> thermistor -> ADC pin -> R_FIXED -> GND, so
  //   adc / ADC_MAX = R_FIXED / (R_therm + R_FIXED)
  // Solve for the thermistor's resistance:
  float rTherm = R_FIXED * (ADC_MAX - adc) / adc;

  // Beta equation: 1/T = 1/T0 + ln(R/R0) / B   (T in kelvin; T0 = 25 C = 298.15 K)
  float invT = 1.0 / 298.15 + log(rTherm / THERM_R0) / THERM_B;
  return 1.0 / invT - 273.15;            // kelvin -> degrees C
}

// SETUP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void setup() {
  // --- SERIAL ---
  Serial.begin(115200);

  // --- LEDs: power-on self test, R, G, B for 1000 ms each ---
  const uint8_t pins[3] = {LED_R, LED_G, LED_B};
  for (uint8_t p : pins) { analogWrite(p, 255); delay(1000); analogWrite(p, 0); }

  // --- THERMISTOR: use the ADC's full 12 bits (the default is 10) ---
  analogReadResolution(12);
  tempX10 = (int16_t)lroundf(readTemperatureC() * 10);   // have a value ready before the first request

  // --- I2C: become a peripheral at MY_ADDR ---
  Wire.setSDA(PIN_SDA);
  Wire.setSCL(PIN_SCL);
  Wire.begin(MY_ADDR);                   // an address in begin() = peripheral mode
  Wire.onRequest(requestEvent);          // the Uno reads from us -> requestEvent()

  Serial.println("===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===");
  Serial.println("Lab 8 Task 3: I2C temperature sensor at address 0x30");
}

// LOOP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void loop() {
  static uint32_t lastRead = 0;
  static uint32_t lastPrint = 0;

  // --- THERMISTOR: update the temperature 10 times per second ---
  if (millis() - lastRead >= 100) {
    lastRead = millis();
    tempX10 = (int16_t)lroundf(readTemperatureC() * 10);   // e.g. 21.5 C -> 215
  }

  // --- SERIAL: once a second, show the temperature and the two bytes we'd send ---
  if (millis() - lastPrint >= 1000) {
    lastPrint = millis();
    int16_t t = tempX10;
    char buf[64];
    snprintf(buf, sizeof(buf), "  -> sends 0x%02X 0x%02X", (uint8_t)(t >> 8), (uint8_t)(t & 0xFF));
    Serial.print("T = ");
    Serial.print(t / 10.0, 1);
    Serial.print(" C");
    Serial.println(buf);
  }
}

// ===+=== ===+=== ===+=== ===+=== ===+=== END OF SKETCH ===+=== ===+=== ===+=== ===+=== ===+===
// ===+=== ===+=== ===+=== ===+=== ===+=== END OF SKETCH ===+=== ===+=== ===+=== ===+=== ===+===
// ===+=== ===+=== ===+=== ===+=== ===+=== END OF SKETCH ===+=== ===+=== ===+=== ===+=== ===+===
