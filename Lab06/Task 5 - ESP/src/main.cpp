// Hosts a web page (ESP32 as WiFi access point) with a toggle button and a
// servo slider. Each change is forwarded to the HM-10 over BLE.
//
// Messages sent to the trinket, one per line:
//   "L0\n" / "L1\n"   -> button state (off / on)
//   "S<deg>\n"        -> servo angle 0-180, e.g. "S90\n"
//
// Connect a phone/laptop to the WiFi network below, then open http://192.168.4.1

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <BLEDevice.h>

// Your HM-10's address (from AT+ADDR?), lowercase with colons
#define HM10_ADDRESS "84:c6:92:e2:e1:cf"

// Access point credentials (password must be 8+ characters)
const char* ssid     = "jon-cmpe-3990-lab6";
const char* password = "123456789";

WebServer server(80);
BLERemoteCharacteristic* characteristic = nullptr;

int button_state = 0;   // last value sent for the button
int servo_deg    = 90;  // last value sent for the slider

// ---------------------------------------------------------------------------
// Web page (stored in flash). The slider sends on "input" but is throttled so
// we don't flood the BLE link.
const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Trinket Control</title>
<style>
  body { font-family: sans-serif; text-align: center; margin-top: 40px; }
  button { font-size: 1.5em; padding: 15px 40px; border: none; border-radius: 8px;
           color: white; background: #888; }
  button.on { background: #2a9d4a; }
  input[type=range] { width: 80%; max-width: 400px; margin-top: 30px; }
  .val { font-size: 1.5em; }
</style>
</head>
<body>
  <h2>Trinket Control</h2>
  <button id="btn" onclick="toggle()">OFF</button>
  <div>
    <input type="range" id="slider" min="0" max="180" value="%DEG%">
    <p class="val">Angle: <span id="deg">%DEG%</span>&deg;</p>
  </div>
<script>
  let state = %STATE%;
  const btn = document.getElementById('btn');
  const slider = document.getElementById('slider');
  const deg = document.getElementById('deg');

  function draw() {
    btn.textContent = state ? 'ON' : 'OFF';
    btn.className = state ? 'on' : '';
  }
  draw();

  function toggle() {
    state = state ? 0 : 1;
    draw();
    fetch('/button?state=' + state);
  }

  // Throttle slider updates to one request every 100 ms
  let pending = false, lastSent = -1;
  function sendAngle() {
    if (pending || slider.value == lastSent) return;
    pending = true;
    lastSent = slider.value;
    fetch('/servo?angle=' + lastSent).finally(() => {
      setTimeout(() => { pending = false; sendAngle(); }, 100);
    });
  }
  slider.addEventListener('input', () => { deg.textContent = slider.value; sendAngle(); });
  slider.addEventListener('change', sendAngle);
</script>
</body>
</html>
)rawliteral";

// ---------------------------------------------------------------------------
void sendMessage(const String& message) {
  if (characteristic == nullptr) {
    Serial.println("Not connected to HM-10, message dropped");
    return;
  }
  String line = message + "\n";
  characteristic->writeValue((uint8_t*)line.c_str(), line.length());
  Serial.print("Sent: ");
  Serial.print(line);
}

void handleRoot() {
  String page = FPSTR(PAGE);
  page.replace("%DEG%", String(servo_deg));
  page.replace("%STATE%", String(button_state));
  server.send(200, "text/html", page);
}

void handleButton() {
  if (!server.hasArg("state")) {
    server.send(400, "text/plain", "missing state");
    return;
  }
  button_state = server.arg("state").toInt() ? 1 : 0;
  sendMessage("L" + String(button_state));
  server.send(200, "text/plain", String(button_state));
}

void handleServo() {
  if (!server.hasArg("angle")) {
    server.send(400, "text/plain", "missing angle");
    return;
  }
  servo_deg = constrain(server.arg("angle").toInt(), 0, 180);
  sendMessage("S" + String(servo_deg));
  server.send(200, "text/plain", String(servo_deg));
}

// ---------------------------------------------------------------------------
void connectHM10() {
  BLEDevice::init("");
  BLEClient& client = *BLEDevice::createClient();

  if (!client.connect(BLEAddress(HM10_ADDRESS))) {
    Serial.println("Could not connect to HM-10");
    return;
  }

  BLERemoteService* service = client.getService(BLEUUID("FFE0"));
  if (service == nullptr) {
    Serial.println("FFE0 service not found");
    return;
  }

  characteristic = service->getCharacteristic(BLEUUID("FFE1"));
  if (characteristic == nullptr) {
    Serial.println("FFE1 characteristic not found");
    return;
  }

  Serial.println("Connected to HM-10");
}

void setup() {
  Serial.begin(115200);

  connectHM10();

  WiFi.softAP(ssid, password);
  Serial.print("Access point started. Open http://");
  Serial.println(WiFi.softAPIP());   // 192.168.4.1

  server.on("/", handleRoot);
  server.on("/button", handleButton);
  server.on("/servo", handleServo);
  server.onNotFound([]() { server.send(404, "text/plain", "not found"); });
  server.begin();
}

void loop() {
  server.handleClient();
}
