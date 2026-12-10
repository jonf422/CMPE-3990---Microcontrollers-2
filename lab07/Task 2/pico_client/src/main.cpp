// Lab 7 demo: Pico W as a JSON client of a Flask server on your laptop
// Based on code by the CMPE 3990 TA, generated iteratively with Gemini;
// revised with Claude (Anthropic), Oct-Nov 2026.
//
// Every POLL_MS milliseconds the Pico W:
//   1. reads its internal temperature sensor,
//   2. POSTs {"temp_c": 23.45} to the laptop,
//   3. reads the reply {"led": 0 to 100} and dims the LED with PWM.
// The Pico W only learns about a button press when it next checks in.
// That is a "pull" design, and the delay is something you can measure.

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "secrets.h"   // WIFI_SSID, WIFI_PASSWORD, SERVER_URL (in the include/ folder)

const int LED_PIN = 17;   // LED on GPIO 17
const int photo_res_pin = 28; // Photoresistor on ADC 2
const unsigned long POLL_MS = 2000;
const int PWM_RANGE = 255;    // analogWrite() range: 0 = off, 255 = full brightness

void setup() {
    Serial.begin(115200);
    // Wait up to 10 s for the serial monitor to open, so setup() messages
    // aren't lost. Tip: use PlatformIO's "Upload and Monitor" task.
    while (!Serial && millis() < 10000) delay(10);
    pinMode(LED_PIN, OUTPUT);
    analogWriteRange(PWM_RANGE);   // PWM duty cycle from 0 to PWM_RANGE
    analogWrite(LED_PIN, 0);       // start with the LED off

    Serial.print("Connecting to ");
    Serial.print(WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    int tries = 0;
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
        if (++tries % 20 == 0) {              // the first attempt sometimes fails:
            Serial.println(" retrying");      // every 10 s, start over
            WiFi.disconnect();
            WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        }
    }
    Serial.print("\nWiFi connected. Pico W address: ");
    Serial.println(WiFi.localIP());
    Serial.print("Talking to: ");
    Serial.println(SERVER_URL);
}

void loop() {
    if (WiFi.status() == WL_CONNECTED) {
        // ---- 1. Read a sensor ----
        float light = analogRead(photo_res_pin);   // Read the photoresistor value

        // ---- 2. Pack it as JSON: {"light": 123} ----
        JsonDocument doc;
        doc["light"] = light;                    // send a number, not a string
        String jsonPayload;
        serializeJson(doc, jsonPayload);

        // ---- 3. POST it to Flask and read the reply ----
        HTTPClient http;
        http.begin(SERVER_URL);
        http.useHTTP10(true);   // simple HTTP/1.0: one request per connection
        http.addHeader("Content-Type", "application/json");
        int httpCode = http.POST(jsonPayload);

        if (httpCode == 200) {
            // Parse the reply straight from the network stream: expect {"led": 0} to {"led": 100}.
            // (http.getString() can return before the body arrives, giving an empty reply.)
            JsonDocument responseDoc;
            DeserializationError err = deserializeJson(responseDoc, http.getStream());
            if (err) {
                Serial.print("Reply was not JSON (");
                Serial.print(err.c_str());
                Serial.println(")");
            } else {
                // "led" is a brightness percentage, 0 (off) to 100 (full).
                int brightness = responseDoc["led"] | 0;       // default 0 if "led" is missing
                brightness = constrain(brightness, 0, 100);    // ignore out-of-range values
                int duty = map(brightness, 0, 100, 0, PWM_RANGE);
                analogWrite(LED_PIN, duty);                     // PWM dims the LED
                Serial.print("Sent ");
                Serial.print(jsonPayload);
                Serial.print("  got ");
                serializeJson(responseDoc, Serial);
                Serial.println();
            }
        } else if (httpCode > 0) {
            // The server answered, but not with success: usually a wrong path or port.
            Serial.print("Server replied with HTTP ");
            Serial.print(httpCode);
            Serial.println(". Check the path in SERVER_URL.");
        } else {
            // Negative codes: no answer at all (wrong IP, firewall, Flask not running).
            Serial.print("No reply from server: ");
            Serial.println(http.errorToString(httpCode));
        }
        http.end();
    } else {
        Serial.println("WiFi lost; waiting...");
    }

    delay(POLL_MS);
}
