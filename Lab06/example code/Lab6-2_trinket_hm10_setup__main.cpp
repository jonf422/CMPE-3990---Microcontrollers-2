/* Dr. Tony Barsic
 * University of Vermont
 * Department of Electrical Engineering
 * CMPE 3990: Microcontrollers 2
 * 24 Oct 2026
 *
 * Code written by Claude!!
 * Trinket M0 - read the HM-10's address and give it a new name
 * 1. Change NEW_NAME below (up to 12 characters, no spaces)
 * 2. Upload, then open the Serial Monitor (9600 baud)
 * The HM-10 must NOT be connected to anything while you do this. */

#include <Arduino.h>
auto& hm10 = Serial1;   // another name for Serial1 for better readability
#define NEW_NAME "TONYS-HM10"

// Print everything the HM-10 has sent so far, then start a new line
void showReply() {
  while (hm10.available()) {
    Serial.write(hm10.read());
  }
  Serial.println();
}

void setup() {
  Serial.begin(9600);    // USB to the computer
  hm10.begin(9600);   // HM-10
  while (!Serial);       // wait until the Serial Monitor is open
  delay(500);

  // Throwaway command: clears any junk byte the HM-10 picked up
  // while the Trinket was resetting. Its reply is discarded.
  hm10.print("AT");
  delay(500);
  while (hm10.available()) {
    hm10.read();
  }

  hm10.print("AT+ADDR?");          // ask for the address
  delay(1000);
  showReply();

  hm10.print("AT+NAME" NEW_NAME);  // set the new name
  delay(1000);
  showReply();

  hm10.print("AT+RESET");          // restart so the name takes effect
  delay(2000);
  showReply();

  hm10.print("AT+NAME?");          // confirm the new name
  delay(1000);
  showReply();
}

void loop() {
}