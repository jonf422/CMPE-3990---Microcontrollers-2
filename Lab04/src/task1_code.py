import usb_hid
import time
import board
import digitalio
import sys
import lib.button
from lib.adafruit_hid.keyboard import Keyboard 
from lib.adafruit_hid.keycode import Keycode


LED = digitalio.DigitalInOut(board.D13)
LED.direction = digitalio.Direction.OUTPUT
LED.value = 0

panic_button = lib.button.Button(board.D2)

panic_status = panic_button.pressed()

if panic_status:
    print("Panicking")
    while 1:
        LED.value = not LED.value
        time.sleep(.5)

kbd = Keyboard(usb_hid.devices)

time.sleep(5)

while 1:
    kbd.send(Keycode.C)
    kbd.send(Keycode.M)
    kbd.send(Keycode.P)
    kbd.send(Keycode.E)
    kbd.send(Keycode.SPACE)
    kbd.send(Keycode.THREE)
    kbd.send(Keycode.NINE)
    kbd.send(Keycode.NINE)
    kbd.send(Keycode.ZERO)
    kbd.send(Keycode.ENTER)
    time.sleep(2)