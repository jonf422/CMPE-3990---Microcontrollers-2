import usb_hid
import time
import board
import digitalio
import lib.button
from lib.adafruit_hid.keyboard import Keyboard 
from lib.adafruit_hid.keycode import Keycode


LED = digitalio.DigitalInOut(board.D13)
LED.direction = digitalio.Direction.OUTPUT
LED.value = 0

panic_button = lib.button.Button(board.D2)
hid_button = lib.button.Button(board.D3)

panic_status = panic_button.update()

if panic_status:
    print("Panicking")
    while 1:
        LED.value = not LED.value
        time.sleep(.5)

kbd = Keyboard(usb_hid.devices)

time.sleep(5)

while 1:
    if hid_button.update():
        kbd.send(Keycode.O)
    time.sleep(.01)