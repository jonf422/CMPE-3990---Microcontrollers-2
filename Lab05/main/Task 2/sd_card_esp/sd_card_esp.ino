/* ESP32 #1: Access Point + web server + SD card logger
 *
 * The client sends a temperature once per second as a URL parameter:
 *     http://192.168.4.1/temp?val=23.45
 * This board logs each reading to a new CSV on the SD card
 * (/log_000.csv, /log_001.csv, ...) and replies "success" or "fail".
 *
 * SD card module (SPI, VSPI default pins):
 *   CS   -> GPIO5
 *   MOSI -> GPIO23
 *   MISO -> GPIO19
 *   SCK  -> GPIO18
 *   VCC  -> 3V3 (or 5V if the module has its own regulator)
 *   GND  -> GND
 *
 * Onboard LED (GPIO2) status codes:
 *   1 long blink (1 s)     = power on
 *   3 blinks               = SD card ready, log file opened
 *   1 short blink          = reading written to file
 *   2 blinks (after pause) = data flushed to card (every 10 lines)
 *   10 fast blinks         = SD write failed / retrying SD init
 */

// INITIALIZATION ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <SPI.h>
#include <SD.h>

// Access point network credentials
const char* ssid = "jon-cmpe-3990-lab5";
const char* password = "123456789";
AsyncWebServer server(80);

// ---------- Pins ----------
const int SD_CS   = 5;
const int PIN_LED = 2;

// ---------- Logging ----------
const uint32_t SD_RETRY_MS = 5000;  // retry SD if it fails / is removed
const int      FLUSH_EVERY = 10;    // flush to card every N lines

File     logFile;
char     filename[16];
bool     sdOk      = false;
uint32_t lastSdTry = 0;
uint32_t lineCount = 0;

// ---------- Shared between the web callback and loop() ----------
// The web callback runs in a separate background task, so it must not
// call delay() or do slow SD work. It just stores the reading and sets
// a flag; loop() does the actual file writing.
volatile bool     newReading = false;
volatile float    latestTemp = 0;
volatile uint32_t latestTime = 0;

// ===+=== LED blinker ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void blinkLED(int pinLED, int nBlinks, int halfPeriodMs) {
  for (int k = 0; k < nBlinks; k++) {
    digitalWrite(pinLED, HIGH); delay(halfPeriodMs);
    digitalWrite(pinLED, LOW);  delay(halfPeriodMs);
  }
}

// ===+=== Open a new log file ===+=== ===+=== ===+=== ===+=== ===+===
bool openNewLogFile() {
  for (int i = 0; i < 1000; i++) {
    snprintf(filename, sizeof(filename), "/log_%03d.csv", i);
    if (!SD.exists(filename)) {
      logFile = SD.open(filename, FILE_WRITE);
      if (!logFile) return false;
      logFile.println("millis,temp_C");
      logFile.flush();
      Serial.printf("Logging to %s\n", filename);
      return true;
    }
  }
  Serial.println("No free filenames (log_000..999 all used)");
  return false;
}

// ===+=== SD init ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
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
  bool ok = openNewLogFile();
  if (ok) blinkLED(PIN_LED, 3, 150);  // 3 blinks = SD ready
  return ok;
}

// ===+=== Save one reading to the SD card ===+=== ===+=== ===+=== ===+===
bool save_val(uint32_t t, float tempC) {
  char line[64];
  snprintf(line, sizeof(line), "%lu,%.2f", (unsigned long)t, tempC);
  Serial.println(line);

  if (!sdOk) return false;

  size_t bytesWritten = logFile.println(line);
  if (bytesWritten == 0) {  // write failed: card removed or full
    Serial.println("SD write failed, will retry");
    blinkLED(PIN_LED, 10, 20);
    logFile.close();
    sdOk = false;
    return false;
  }
  blinkLED(PIN_LED, 1, 50);  // 1 short blink = written

  // flush every FLUSH_EVERY lines so data actually reaches the card
  if (++lineCount % FLUSH_EVERY == 0) {
    logFile.flush();
    delay(300);
    blinkLED(PIN_LED, 2, 100);  // 2 blinks = flushed
  }
  return true;
}

// SETUP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  blinkLED(PIN_LED, 1, 1000);  // power-on signal

  // SD card
  sdOk = initSD();
  lastSdTry = millis();

  // Access point
  Serial.print("Setting AP (Access Point)... ");
  WiFi.softAP(ssid, password);
  Serial.print("AP IP address: ");
  Serial.println(WiFi.softAPIP());

  // /temp?val=23.45
  server.on("/temp", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (!request->hasParam("val")) {
      request->send(400, "text/plain", "fail: missing val\n");
      return;
    }
    latestTemp = request->getParam("val")->value().toFloat();
    latestTime = millis();
    newReading = true;  // loop() will write it to the card
    request->send(200, "text/plain", sdOk ? "success\n" : "fail: SD not ready\n");
  });

  server.begin();
}

// LOOP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void loop() {
  uint32_t now = millis();

  // Retry SD if it isn't working
  if (!sdOk && now - lastSdTry >= SD_RETRY_MS) {
    blinkLED(PIN_LED, 10, 20);
    lastSdTry = now;
    sdOk = initSD();
  }

  // Write any reading that arrived from the client
  if (newReading) {
    newReading = false;
    save_val(latestTime, latestTemp);
  }
}