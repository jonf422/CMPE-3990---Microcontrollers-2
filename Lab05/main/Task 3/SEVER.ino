#include "WiFi.h"
#include "ESPAsyncWebServer.h"
// Set access point network credentials
const char* ssid = "jon-cmpe-3990-lab5";
const char* password = "123456789";

const byte button_pin_1 = 15;
const byte button_pin_2 = 4;
const byte button_pin_3 = 5;
// Create AsyncWebServer object on port 80
AsyncWebServer server(80);

void setup() {
  pinMode(button_pin_1,INPUT_PULLUP);
  pinMode(button_pin_2,INPUT_PULLUP);
  pinMode(button_pin_3,INPUT_PULLUP);


  // Serial port for debugging purposes
  Serial.begin(115200);
  Serial.println();
  Serial.println("===+=== ===+=== ===+===");
  Serial.println();
  // int STATE_LED_EX = LOW; //LED state starts at HIGH

  // Setting the ESP as an access point
  Serial.print("Setting AP (Access Point)…");
  // Remove the password parameter, if you want the AP (Access Point) to be open
  WiFi.softAP(ssid, password);
  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(IP);

  server.on("/button1", HTTP_GET, [](AsyncWebServerRequest *request) {
    int state = digitalRead(button_pin_1);
  request->send(200, "text/plain", String(state));
});
  server.on("/button2", HTTP_GET, [](AsyncWebServerRequest *request) {
    int state = digitalRead(button_pin_2);
  request->send(200, "text/plain", String(state));
});
  server.on("/button3", HTTP_GET, [](AsyncWebServerRequest *request) {
    int state = digitalRead(button_pin_3);
  request->send(200, "text/plain", String(state));
});
  server.begin();

}

void loop(){

}


