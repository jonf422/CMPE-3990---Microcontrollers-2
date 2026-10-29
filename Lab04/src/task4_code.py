import usb_hid
import time
import board
import digitalio
import button
from adafruit_hid.keyboard import Keyboard
from adafruit_hid.keycode import Keycode

# ----- LED Init ------------------------ #
LED = digitalio.DigitalInOut(board.D13)
LED.direction = digitalio.Direction.OUTPUT
LED.value = 0

# ----------- Button Init ----------------#
panic_button = button.Button(board.D2)
up_button = button.Button(board.D3)
down_button = button.Button(board.D1)
left_button = button.Button(board.D4)
right_button = button.Button(board.D0)

panic_status = panic_button.update()

if panic_status:
    print("Panicking")
    while 1:
        LED.value = not LED.value
        time.sleep(.5)

kbd = Keyboard(usb_hid.devices)

time.sleep(5)

keys = [
    (up_button, Keycode.UP_ARROW),
    (down_button, Keycode.DOWN_ARROW),
    (left_button, Keycode.LEFT_ARROW),
    (right_button, Keycode.RIGHT_ARROW),
]

while 1:
    for b, k in keys:
        event = b.update()
        if event == 1: kbd.press(k)
        elif event == 0: kbd.release(k)
    time.sleep(0.01)