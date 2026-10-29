/* Dr. Tony Barsic
 * University of Vermont
 * Department of Electrical Engineering
 * CMPE 3990: Microcontrollers 2
 * 13 Oct 2026
 *
 * This code prints info about an ESP32 Chip.
 * This code was written by Claude */

#include <WiFi.h>

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);   // start the radio so the MAC is available
  delay(1000);
  Serial.printf("Chip model:    %s\n", ESP.getChipModel());
  Serial.printf("Revision:      %d\n", ESP.getChipRevision());
  Serial.printf("Cores:         %d\n", ESP.getChipCores());
  Serial.printf("CPU freq:      %d MHz\n", ESP.getCpuFreqMHz());
  Serial.printf("Flash size:    %d MB\n", ESP.getFlashChipSize() / (1024 * 1024));
  Serial.printf("PSRAM size:    %d bytes\n", ESP.getPsramSize());
  Serial.printf("MAC address:   %s\n", WiFi.macAddress().c_str());
}

void loop() {}