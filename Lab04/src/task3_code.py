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

panic_status = panic_button.pressed()

if panic_status:
    print("Panicking")
    while 1:
        LED.value = not LED.value
        time.sleep(.5)

kbd = Keyboard(usb_hid.devices)

time.sleep(5)

while 1:
    if up_button.pressed(): kbd.send(Keycode.UP_ARROW)
    if down_button.pressed(): kbd.send(Keycode.DOWN_ARROW)
    if left_button.pressed(): kbd.send(Keycode.LEFT_ARROW)
    if right_button.pressed(): kbd.send(Keycode.RIGHT_ARROW)
    time.sleep(0.01)