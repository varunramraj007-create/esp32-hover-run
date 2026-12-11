"""hover_input.py - pretend sensors for the laptop window.

The mouse stands in for the hand over the sonar (pointer height in the
window = hand height), a click or Space for a swipe over the light sensor,
M for the motion sensor and Esc for the BOOT button. Readings arrive the
way the real sonar sends them: one every second tick, a few mm of jitter.
"""
import random

ROOM_LIGHT = 3000
SWIPE_LIGHT = 1200
SWIPE_TICKS = 8
MOTION_TICKS = 30
BOOT_TICKS = 3
JITTER_MM = 3
DEFAULT_CALIB = (50, 350)


def mouse_to_mm(y, height, calib=DEFAULT_CALIB):
    """Pointer y in a window of `height` px -> hand distance in mm.

    Top of the window = the far end of the calibration (drone at the top),
    bottom = the near end. None when the pointer is outside the window.
    """
    if y is None or y < 0 or y >= height:
        return None
    near, far = calib
    frac = 1.0 - y / (height - 1)
    return round(near + frac * (far - near))


class SensorSim:
    """Turns mouse and key events into per-tick sensor values."""

    def __init__(self, seed=None):
        self._rng = random.Random(seed)
        self._tick = 0
        self._last_mm = -1
        self._swipe = self._motion = self._boot = 0

    def swipe(self):
        self._swipe = SWIPE_TICKS

    def motion(self):
        self._motion = MOTION_TICKS

    def boot(self):
        self._boot = BOOT_TICKS

    def sample(self, mm):
        """One tick: returns (dist_mm, fresh, light, motion, boot)."""
        fresh = self._tick % 2 == 0
        if fresh:
            jitter = self._rng.randint(-JITTER_MM, JITTER_MM)
            self._last_mm = -1 if mm is None else max(0, mm + jitter)
        light = SWIPE_LIGHT if self._swipe > 0 else ROOM_LIGHT
        motion, boot = self._motion > 0, self._boot > 0
        self._swipe = max(0, self._swipe - 1)
        self._motion = max(0, self._motion - 1)
        self._boot = max(0, self._boot - 1)
        self._tick += 1
        return (self._last_mm, int(fresh), light, int(motion), int(boot))
