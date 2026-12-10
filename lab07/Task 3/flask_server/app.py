## Lab 7 demo: Flask server (runs on your laptop)
## Based on code by the CMPE 3990 TA, generated iteratively with Gemini;
## revised with Claude (Anthropic), Oct 2026.
##
## Three things must match between this file and the Pico W's main.cpp:
##   1. The port   (5000 here, ":5000" in SERVER_URL)
##   2. The path   ("/api/data" here and in SERVER_URL)
##   3. The JSON key name ("led")
## Most Lab 7 bugs are a mismatch in one of these three.

import socket
import time
from flask import Flask, render_template_string, jsonify, request, redirect

app = Flask(__name__)

# Shared state: the laptop remembers the desired LED state.
led_state = 0   # 0 = off, 1 = on

# ---- LATENCY MEASUREMENT (Task 3) ----
# Goal: how long between a button press on the phone and the
# Pico's next poll, when it learns about the change?
# Idea: when a button is pressed, record the time (time.time()).
# When the Pico polls next, compute and print the elapsed time.
# Think about:
#   - Where should the press time be stored so both routes can see it?
#   - What should happen to it after you report the latency?
#   - What if the button is pressed twice before the next poll?
# (You'll need to import time at the top of this file.)
#
# Answers used here:
#   - Module-level globals, visible to both routes.
#   - After reporting, reset press_time to None so later polls with no new
#     press aren't counted.
#   - Pressed twice before a poll: keep the FIRST press time, since that is how
#     long the user has been waiting. (Two presses cancel out: the LED ends
#     where it started.)
# ---------------------------------------
press_time = None      # time.time() of the oldest unreported press, or None
presses_pending = 0    # presses since the last poll
latencies = []         # every measured press -> poll delay, in seconds
first_poll = None      # time of the first poll, for requests per minute (3.C)
poll_count = 0         # polls received since first_poll

HTML_TEMPLATE = """
<!DOCTYPE html>
<html>
<head>
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Pico W Control Lab</title>
    <style>
        body { font-family: Arial; text-align: center; margin-top: 50px; background: #f4f4f9; }
        .box { background: white; padding: 20px; display: inline-block; border-radius: 8px; box-shadow: 0 4px 6px rgba(0,0,0,0.1); }
        .btn { padding: 15px 30px; font-size: 18px; border: none; border-radius: 5px; cursor: pointer; color: white; }
        .on { background-color: #2ecc71; } .off { background-color: #e74c3c; }
        .note { color: #888; font-size: 14px; }
    </style>
</head>
<body>
    <div class="box">
        <h2>LED Remote Control</h2>
        <form action="/toggle" method="POST">
            <button class="btn {{ 'off' if led == 1 else 'on' }}">
                {{ 'Turn LED OFF' if led == 1 else 'Turn LED ON' }}
            </button>
        </form>
    </div>
</body>
</html>
"""

# ---------- Routes for the phone (a person with a browser) ----------

@app.route('/')
def index():
    return render_template_string(HTML_TEMPLATE, led=led_state)

@app.route('/toggle', methods=['POST'])
def toggle_led():
    global led_state, press_time, presses_pending
    led_state = 1 - led_state
    # Task 3: record the press time here
    if press_time is None:
        press_time = time.time()
    presses_pending += 1
    print(f"Phone toggled LED -> {led_state}")
    return redirect('/')   # send the browser back to the control page

# ---------- Route for the Pico W (a program, speaking JSON) ----------

@app.route('/api/data', methods=['POST'])
def handle_pico():
    global press_time, presses_pending, first_poll, poll_count
    now = time.time()
    data = request.get_json(silent=True) or {}   # {} if the body isn't valid JSON
    # Task 3: compute and print the latency here
    if press_time is not None:
        latency = now - press_time
        latencies.append(latency)
        n = len(latencies)
        extra = f" ({presses_pending} presses, first one timed)" if presses_pending > 1 else ""
        print(f"LATENCY {latency:.3f} s{extra}   "
              f"[n={n} mean={sum(latencies)/n:.3f} "
              f"min={min(latencies):.3f} max={max(latencies):.3f}]")
        press_time = None
        presses_pending = 0

    # Requests per minute (3.C), averaged since the first poll.
    if first_poll is None:
        first_poll = now
    poll_count += 1
    elapsed = now - first_poll
    if elapsed > 0:
        print(f"  {poll_count} polls in {elapsed:.0f} s = {poll_count * 60 / elapsed:.1f} per minute")
    print(f"Pico W checked in: {data}  -> replying led={led_state}")
    return jsonify({"led": led_state})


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
