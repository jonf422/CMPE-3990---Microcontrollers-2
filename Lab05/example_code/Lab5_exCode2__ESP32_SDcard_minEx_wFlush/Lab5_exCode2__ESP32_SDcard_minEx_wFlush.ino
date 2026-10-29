/* Dr. Tony Barsic
 * University of Vermont
 * Department of Electrical Engineering
 * CMPE 3990: Microcontrollers 2
 * 14 Oct 2026
 * The purpose of this script: Use an ESP32 + SD card 
 * MINIMUM WORKING EXAMPLE
 * Based on code written by Claude.
 *
 * The purpose of this script: Log analog readings (GPIO34) once per second
 * to a new CSV file on an SD card (/log_000.csv, /log_001.csv, ...).
 * Data is flushed to the card every 10 lines. If the card fails or is
 * removed, the ESP32 retries every 5 s and resumes logging in a new file.
 * Onboard LED (GPIO2) status codes:
 *   1 long blink (1 s)    = power on
 *   3 blinks              = SD card ready, log file opened
 *   1 short blink         = line written to file
 *   2 blinks (after pause)= data flushed to card (every 10 lines)
 *   10 fast blinks        = SD write failed / retrying SD init
 */

/*
  ESP32  + SD Card Logger
  ---------------------------------
  SD card module (SPI, VSPI default pins):
    CS   -> GPIO5
    MOSI -> GPIO23
    MISO -> GPIO19
    SCK  -> GPIO18
    VCC  -> 3V3 (or 5V if the module has its own regulator)
    GND  -> GND

  Notes:
  - Card must be FAT32 formatted.
  - Creates a new file each boot: /log_000.csv, /log_001.csv, ...
*/

#include <SPI.h>
#include <SD.h>

// ---------- Pins ----------
const int SD_CS     = 5;
const int PIN_LED   = 2;

// ---------- Logging ----------
const uint32_t LOG_INTERVAL_MS  = 1000;  // one reading per second
const uint32_t SD_RETRY_MS      = 5000;  // retry SD if it fails / is removed
const int      FLUSH_EVERY      = 10;    // flush to card every N lines

File     logFile;
char     filename[16];
bool     sdOk       = false;
uint32_t lastLog    = 0;
uint32_t lastSdTry  = 0;
uint32_t lineCount  = 0;

// ===+=== LED blinker code ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void blinkLED(int pinLED, int nBlinks, int halfPeriodMs) {
  for(int k=0; k<nBlinks; k++){
    digitalWrite(pinLED, HIGH); delay(halfPeriodMs);
    digitalWrite(pinLED, LOW); delay(halfPeriodMs);
  }
}

// ===+=== File Management Function ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
bool openNewLogFile() {
  for (int i = 0; i < 1000; i++) {
    snprintf(filename, sizeof(filename), "/log_%03d.csv", i);
    if (!SD.exists(filename)) {
      logFile = SD.open(filename, FILE_WRITE);
      if (!logFile) return false;
      logFile.println("millis,adc");
      logFile.flush();
      Serial.printf("Logging to %s\n", filename);
      return true;
    }
  }
  Serial.println("No free filenames (log_000..999 all used)");
  return false;
}

// ===+=== SD Card Reader Init Function ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
bool initSD() {
  SD.end();
  if (!SD.begin(SD_CS)) {
    Serial.println("SD init failed");
    return false;
  }
  if (SD.cardType() == CARD_NONE) {
    Serial.println("No SD card");
    return false;
  }
  // as long as no errors, open the log file
  bool ok = openNewLogFile();
  if (ok) blinkLED(PIN_LED, 3, 150);  // 3 blinks = SD ready
  return ok;
}

// ===+=== SETUP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void setup() {
  Serial.begin(115200);

  pinMode(PIN_LED, OUTPUT);
  blinkLED(PIN_LED, 1, 1000); //power-on signal (plus allows serial comm time to connect)

  sdOk = initSD();
  lastSdTry = millis();
}

// ===+=== LOOP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void loop() {
  uint32_t now = millis();

  // Retry SD if it isn't working
  if (!sdOk && now - lastSdTry >= SD_RETRY_MS) {
    blinkLED(PIN_LED, 10, 20); // fast blinks as warning
    lastSdTry = now;
    sdOk = initSD();
  }

  if (now - lastLog < LOG_INTERVAL_MS) return;
  lastLog = now;

  // generate a line of data, print to serial monitor
  char line[64];
  snprintf(line, sizeof(line), "%lu,%d", (unsigned long)now, analogRead(34));
  Serial.println(line);

  if (sdOk) {
    //digitalWrite(PIN_LED, HIGH); // too short to see (unless you REALLY look)
    size_t bytesWritten = logFile.println(line);   // write the data
    //digitalWrite(PIN_LED, LOW); // too short to see
    // blinkLED(PIN_LED, 1, 50); // actually, move this AFTER the error check!

    // write error check:
    if (bytesWritten == 0) {  // write failed: card removed or full
      Serial.println("SD write failed, will retry");
      blinkLED(PIN_LED, 10, 20); // fast blinks as warning
      logFile.close();
      sdOk = false;
      return;
    }
    //success? blink "success" message (1 short blink)
    blinkLED(PIN_LED, 1, 50);

    // FLUSH does two things:
    //  1. Writes any data still sitting in the ESP32’s RAM buffer out to the card.
    //     (println only copies into RAM; unflushed lines are lost on power-off.)
    //  2. Updates the file's directory entry (its size). Without this, even
    //     data already on the card is "invisible" — the file may show as 0 bytes.
    // Flush every FLUSH_EVERY (~10) lines: a tradeoff between speed/wear and data safety.
    if (++lineCount % FLUSH_EVERY == 0) {
      logFile.flush();
      delay(300); // just to differentiate the LED blinking signals
      blinkLED(PIN_LED, 2, 100); // 2 blinks = FLUSHING
    } 
  }
}

// ===+=== END OF CODE ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
// ===+=== ===+=== ===+=== END OF CODE ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
// ===+=== ===+=== ===+=== ===+=== ===+=== END OF CODE ===+=== ===+=== ===+=== ===+=== ===+===
