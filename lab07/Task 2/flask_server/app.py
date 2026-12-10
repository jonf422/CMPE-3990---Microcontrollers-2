## Lab 7 demo: Flask server (runs on your laptop)
## Based on code by the CMPE 3990 TA, generated iteratively with Gemini;
## revised with Claude (Anthropic), Oct 2026.
##
## Three things must match between this file and the Pico W's main.cpp:
##   1. The port   (5000 here, ":5000" in SERVER_URL)
##   2. The path   ("/api/data" here and in SERVER_URL)
##   3. The JSON key names ("light" and "led")
## Most Lab 7 bugs are a mismatch in one of these three.

import socket
from flask import Flask, render_template_string, jsonify, request, redirect

app = Flask(__name__)

# Shared state: the laptop remembers the latest reading and the desired LED brightness.
light = None     # last photoresistor reading from the Pico W (a number, or None)
brightness = 0   # LED brightness in percent: 0 = off, 100 = full

# ---- LATENCY MEASUREMENT (Task 3) ----
# Goal: how long between a slider change on the phone and the
# Pico's next poll, when it learns about the change?
# Idea: when the slider is moved, record the time (time.time()).
# When the Pico polls next, compute and print the elapsed time.
# Think about:
#   - Where should the change time be stored so both routes can see it?
#   - What should happen to it after you report the latency?
#   - What if the slider is moved twice before the next poll?
# (You'll need to import time at the top of this file.)
# ---------------------------------------

HTML_TEMPLATE = """
<!DOCTYPE html>
<html>
<head>
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Pico W Control Lab</title>
    <style>
        body { font-family: Arial; text-align: center; margin-top: 50px; background: #f4f4f9; }
        .box { background: white; padding: 20px; display: inline-block; border-radius: 8px; box-shadow: 0 4px 6px rgba(0,0,0,0.1); }
        .slider { width: 250px; }
        .value { font-size: 24px; font-weight: bold; color: #34495e; }
        .note { color: #888; font-size: 14px; }
    </style>
</head>
<body>
    <div class="box">
        <h2>Pico W Sensor Data</h2>
        <p class="value">
            {% if light is not none %}Light: {{ light|int }}{% else %}No data yet{% endif %}
        </p>
        <p class="note">Reload the page to see a new reading.</p>
        <hr>
        <h2>LED Brightness</h2>
        <form action="/brightness" method="POST">
            <!-- oninput updates the label while dragging; onchange sends the value on release -->
            <input class="slider" type="range" name="brightness" min="0" max="100"
                   value="{{ brightness }}"
                   oninput="document.getElementById('pct').textContent = this.value"
                   onchange="this.form.submit()">
            <p class="value"><span id="pct">{{ brightness }}</span>%</p>
        </form>
    </div>
</body>
</html>
"""

# ---------- Routes for the phone (a person with a browser) ----------

@app.route('/')
def index():
    return render_template_string(HTML_TEMPLATE, light=light, brightness=brightness)

@app.route('/brightness', methods=['POST'])
def set_brightness():
    global brightness
    try:
        value = int(request.form.get('brightness', brightness))
    except ValueError:
        value = brightness                    # ignore anything that isn't a number
    brightness = max(0, min(100, value))      # keep it within 0-100
    # Task 3: record the change time here
    print(f"Phone set brightness -> {brightness}%")
    return redirect('/')   # send the browser back to the control page

# ---------- Route for the Pico W (a program, speaking JSON) ----------

@app.route('/api/data', methods=['POST'])
def handle_pico():
    global light
    data = request.get_json(silent=True) or {}   # {} if the body isn't valid JSON
    if 'light' in data:
        light = data['light']
    # Task 3: compute and print the latency here
    print(f"Pico W checked in: {data}  -> replying led={brightness}")
    return jsonify({"led": brightness})


def laptop_ip():
    """Best guess at this laptop's address on the local network."""
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect(("8.8.8.8", 80))   # no packet is sent; this just picks the outgoing interface
        return s.getsockname()[0]
    except OSError:
        return "unknown (are you connected to WiFi?)"
    finally:
        s.close()


if __name__ == '__main__':
    ip = laptop_ip()
    print("=" * 60)
    print(f"  Phone:  open  http://{ip}:5000")
    print(f"  Pico W: set   SERVER_URL to \"http://{ip}:5000/api/data\"")
    print("=" * 60)
    # host='0.0.0.0' accepts connections from other devices on the network.
    # Never combine that with debug=True: Flask's debugger lets anyone on the
    # network run Python on your laptop.
    app.run(host='0.0.0.0', port=5000, debug=False)
