import digitalio
import time

class Button:
    def __init__(self, pin, hold_delay=0.5, repeat_interval=0.1):
        self.io = digitalio.DigitalInOut(pin)
        self.io.direction = digitalio.Direction.INPUT
        self.io.pull = digitalio.Pull.UP
        self.hold_delay = hold_delay #seconds held before repeating starts
        self.repeat_interval = repeat_interval #seconds between repeats while held
        self.next_repeat = 0
        self.debounce = 0.02 #seconds a new level must hold before it counts
        self.raw = self.io.value
        self.stable = self.raw
        self.changed_at = time.monotonic()


    def update(self):
        #returns 1 continuously while pressed, 0 while released (debounced, non-blocking)
        v = self.io.value
        now = time.monotonic()
        if v != self.raw:
            self.raw = v
            self.changed_at = now
        elif now - self.changed_at >= self.debounce:
            self.stable = v
        return 0 if self.stable else 1  #pull-up: pin reads False when pressed
