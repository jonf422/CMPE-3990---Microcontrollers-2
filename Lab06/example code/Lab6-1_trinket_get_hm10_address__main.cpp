/* Dr. Tony Barsic
 * University of Vermont
 * Department of Electrical Engineering
 * CMPE 3990: Microcontrollers 2
 * 24 Oct 2026
 *
 * Code written by Claude!!
 * Trinket M0 - ask the HM-10 for its address
 * Upload, open the Serial Monitor (9600 baud), and read the reply.
 * The HM-10 must NOT be paired to anything while you do this.
 */

#include <Arduino.h>

void setup() {
  Serial.begin(9600);    // USB to the computer
  Serial1.begin(9600);   // HM-10
  while (!Serial);       // wait until the Serial Monitor is open
  delay(500);

  // Throwaway command: clears any junk byte the HM-10 picked up
  // while the Trinket was resetting. Its reply is discarded.
  Serial1.print("AT");
  delay(500);
  while (Serial1.available()) {
    Serial1.read();
  }

  // Ask for the address ("Bluetooth Device Address", AKA "BD_ADDR")
  Serial1.print("AT+ADDR?");          // genuine HM-10
  //Serial1.print("AT+LADDR\r\n");    // clones (BT05, CC41) use this instead

  delay(1000);                        // give the HM-10 time to answer
  while (Serial1.available()) {       // print the reply
    Serial.write(Serial1.read());
  }
  Serial.println();
}

void loop() {
}
// END OF SKETCH =====================================================