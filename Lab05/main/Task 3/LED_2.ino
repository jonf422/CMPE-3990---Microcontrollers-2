#include <WiFi.h>
#include <HTTPClient.h>
// Set access point network credentials
const char* ssid = "jon-cmpe-3990-lab5";
const char* password = "123456789";

// timing for sending messages
const unsigned long SEND_INTERVAL_MS = 1000;  // one message per second
unsigned long lastSend = 0;
const char* severNameBlink = "http://192.168.4.1/button2";
// We're going to use the on-board (OB) LED as the status indicator
const int LED = 2; //ON BOARD LED 
bool STATE_LED_EX = HIGH; //LED state starts at HIGH

void LED_OFF(){
  STATE_LED_EX = ! STATE_LED_EX;
  digitalWrite(LED,STATE_LED_EX);
}

// const char* buttonEndpoint = "/button2"; // Change to "/button2" for Client 2
// FUNCTION FOR HTTP-GET ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
// FUNCTION FOR HTTP-GET ===+=== ===+=== ===+=== ===+=== ===+=== ===+===

void setup() {

  pinMode(LED, OUTPUT);
  digitalWrite(LED, STATE_LED_EX);
  // Serial port for debugging purposes
  Serial.begin(115200);
  Serial.println();Serial.println("===+=== ===+=== ===+===");Serial.println();
  // connect to the other ESP32's WiFi network
  WiFi.begin(ssid, password);
  Serial.println("Connecting");
  while(WiFi.status() != WL_CONNECTED) { 
    delay(100);
    Serial.print(".");
    // blink OB-LED
  }
  Serial.println("");
  Serial.print("Connected to WiFi network with IP Address: ");
  Serial.println(WiFi.localIP());
}

void loop() {
 if(WiFi.status()== WL_CONNECTED ){
  HTTPClient http;
    
  // Construct full URL: http://<server_ip>/button1
  String url = severNameBlink;
  http.begin(url);
  
  int httpResponseCode = http.GET();
  
  if (httpResponseCode > 0) {
    String payload = http.getString();
    Serial.print("Button State: ");
    Serial.println(payload);
    
      // If using INPUT_PULLUP, "0" means pressed
      if (payload == "0") {
        Serial.println("Button is currently PRESSED!");
        LED_OFF();
      }
    } else {
      Serial.print("Error on HTTP request: ");
      Serial.println(httpResponseCode);
    }
    
    http.end();
  }
  
  delay(100); // Poll every 100ms. Adjust as necessary.
}