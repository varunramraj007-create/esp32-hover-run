#!/usr/bin/env python3
"""hover.py - play Hover Run on the laptop in a window.

    make -C host && python3 host/hover.py

Mouse up and down over the window = your hand over the sonar.
Click or Space = swipe over the light sensor.  M = motion sensor.
Esc = the BOOT button.  The game itself is the same C code the ESP32 runs
(libhover.so); this file only fakes the sensors and shows the frames.
Scores and settings are kept in ~/.hover_run_save. No sound on the laptop.
"""
import ctypes
import os
import sys
import time
import tkinter as tk

from hover_input import SensorSim, mouse_to_mm

HERE = os.path.dirname(os.path.abspath(__file__))
SCALE = 2
SIZE = 240 * SCALE
TICK_S = 1 / 60
FRAME_MS = 33              # about 30 frames a second
MAX_CATCH_UP = 4
SAVE_PATH = os.path.join(os.path.expanduser("~"), ".hover_run_save")
HELP = "mouse = hand height   click/Space = swipe   M = motion   Esc = BOOT"


def load_library():
    path = os.path.join(HERE, "libhover.so")
    if not os.path.exists(path):
        sys.exit("libhover.so is missing: run 'make -C host' first")
    lib = ctypes.CDLL(path)
    lib.hv_init.argtypes = [ctypes.c_char_p, ctypes.c_uint32]
    lib.hv_tick.argtypes = [ctypes.c_int] * 5
    lib.hv_frame_ppm.argtypes = [ctypes.c_char_p]
    return lib


class HoverWindow:
    def __init__(self, root, lib):
        self.root, self.lib = root, lib
        self.sim = SensorSim()
        self.pointer_y = None
        self.frame = ctypes.create_string_buffer(240 * 240 * 3 + 64)
        self.image = None
        self.label = tk.Label(root, bd=0, bg="black")
        self.label.pack()
        tk.Label(root, text=HELP, font=("TkDefaultFont", 9)).pack(fill="x")
        self.label.bind("<Motion>", lambda e: self._set_pointer(e.y))
        self.label.bind("<Leave>", lambda e: self._set_pointer(None))
        self.label.bind("<Button-1>", lambda e: self.sim.swipe())
        root.bind("<space>", lambda e: self.sim.swipe())
        root.bind("<KeyPress-m>", lambda e: self.sim.motion())
        root.bind("<Escape>", lambda e: self.sim.boot())
        self.last = time.monotonic()
        self.debt = 0.0
        self._loop()

    def _set_pointer(self, y):
        self.pointer_y = y

    def _loop(self):
        now = time.monotonic()
        self.debt = min(self.debt + now - self.last, MAX_CATCH_UP * TICK_S)
        self.last = now
        while self.debt >= TICK_S:
            mm = mouse_to_mm(self.pointer_y, SIZE)
            self.lib.hv_tick(*self.sim.sample(mm))
            self.debt -= TICK_S
        self._draw()
        self.root.after(FRAME_MS, self._loop)

    def _draw(self):
        n = self.lib.hv_frame_ppm(self.frame)
        image = tk.PhotoImage(data=self.frame.raw[:n], format="PPM")
        self.image = image.zoom(SCALE, SCALE)
        self.label.configure(image=self.image)


def main():
    lib = load_library()
    lib.hv_init(SAVE_PATH.encode(), int(time.time()) & 0xFFFFFFFF)
    root = tk.Tk()
    root.title("Hover Run")
    root.resizable(False, False)
    HoverWindow(root, lib)
    root.mainloop()


if __name__ == "__main__":
    main()
