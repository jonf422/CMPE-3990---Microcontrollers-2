#include <WiFi.h>
#include <HTTPClient.h>

// Set access point network credentials
const char* ssid = "jon-cmpe-3990-lab5";
const char* password = "123456789";

// timing for sending temperatures
const unsigned long SEND_INTERVAL_MS = 1000;  // one message per second
unsigned long lastSend = 0;
const char* server_send_temp = "http://192.168.4.1/temp";

// We're going to use the on-board (OB) LED as the status indicator
const byte PIN_LED_OB = 2;
bool LED_OB_status = 1;


const int therm_pin = 34;
const float r = 10000;
const float b = 3950;
const float t0 = 298.15;


unsigned long last_send_time = 0;
float last_temp = 0;

float read_temp(int temp_pin){
  int raw = analogRead(temp_pin);
  float res = r * (4095.0 / raw - 1);
  float temperature = 1 / (1 / t0 + 1 / b * log(res / r));
  return temperature - 273.15;
}

// FUNCTION FOR LED BLINKING ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void blinkLED(int pinLED, int nBlinks, int halfPeriodMs) {
  for(int k=0; k<nBlinks; k++){
    digitalWrite(pinLED, HIGH); delay(halfPeriodMs);
    digitalWrite(pinLED, LOW); delay(halfPeriodMs);
  }
}

// FUNCTION FOR HTTP-GET ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
String httpGETRequest(const char* serverName) {
  WiFiClient client;
  HTTPClient http;
    
  // The Domain name with URL path or IP address with path
  http.begin(client, serverName);
  
  // Send HTTP GET request
  int httpResponseCode = http.GET();
  
  String payload = "--"; 
  
  if (httpResponseCode>0) {
    Serial.print("HTTP Response code: ");
    Serial.println(httpResponseCode);
    payload = http.getString();
  }
  else {
    Serial.print("Error code: ");
    Serial.println(httpResponseCode);
  }
  // Free resources
  http.end();

  return payload;
}

// SETUP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_OB, OUTPUT);

  // connect to the other ESP32's WiFi network
  WiFi.begin(ssid, password);
  Serial.println("Connecting");
  while(WiFi.status() != WL_CONNECTED) { 
    delay(100);
    Serial.print(".");
    // blink OB-LED
    LED_OB_status = !LED_OB_status;
    digitalWrite(PIN_LED_OB,LED_OB_status);
  }

  Serial.println("");
  Serial.print("Connected to WiFi network with IP Address: ");
  Serial.println(WiFi.localIP());
  // turn off OB-LED; from here on it only blinks for sends
  LED_OB_status = 0;
  digitalWrite(PIN_LED_OB,LED_OB_status);

  pinMode(therm_pin, INPUT);

}

// LOOP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void loop() {
  unsigned long t = millis();
  if (t - last_send_time >= SEND_INTERVAL_MS){
    last_send_time = t;
    last_temp = read_temp(therm_pin);

    if(WiFi.status()== WL_CONNECTED ){
      // server expects the reading as a URL parameter: /temp?val=23.45
      String url = String(server_send_temp) + "?val=" + String(last_temp, 2);
      Serial.println(url);
      String response = httpGETRequest(url.c_str());
      Serial.println(response);
      blinkLED(PIN_LED_OB, 1, 50);
    }
    else {
      Serial.println("WiFi Disconnected");
    }

  }
    
}
