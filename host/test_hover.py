"""test_hover.py - the laptop window's sensor simulation, and a smoke test
of libhover.so through ctypes (build it first: make -C host)."""
import ctypes
import os
import tempfile
import unittest

from hover_input import SensorSim, mouse_to_mm

HERE = os.path.dirname(os.path.abspath(__file__))
LIB = os.path.join(HERE, "libhover.so")


class MouseMapping(unittest.TestCase):
    def test_top_is_far_bottom_is_near(self):
        self.assertEqual(mouse_to_mm(0, 480), 350)
        self.assertEqual(mouse_to_mm(479, 480), 50)
        self.assertEqual(mouse_to_mm(240, 480), 200)

    def test_outside_the_window_is_no_hand(self):
        self.assertIsNone(mouse_to_mm(None, 480))
        self.assertIsNone(mouse_to_mm(-1, 480))
        self.assertIsNone(mouse_to_mm(480, 480))

    def test_custom_calibration(self):
        self.assertEqual(mouse_to_mm(0, 480, (80, 320)), 320)


class Sensors(unittest.TestCase):
    def test_sonar_reads_every_second_tick_with_small_jitter(self):
        sim = SensorSim(seed=1)
        samples = [sim.sample(200) for _ in range(100)]
        fresh = [s for s in samples if s[1]]
        self.assertEqual(len(fresh), 50)
        self.assertTrue(all(197 <= s[0] <= 203 for s in fresh))

    def test_no_hand_reads_no_echo(self):
        sim = SensorSim()
        self.assertEqual(sim.sample(None)[0], -1)

    def test_swipe_dims_the_light_for_eight_ticks(self):
        sim = SensorSim()
        sim.swipe()
        lights = [sim.sample(None)[2] for _ in range(10)]
        self.assertEqual(lights, [1200] * 8 + [3000] * 2)

    def test_motion_and_boot_last_a_while(self):
        sim = SensorSim()
        sim.motion()
        sim.boot()
        samples = [sim.sample(None) for _ in range(40)]
        self.assertEqual(sum(s[3] for s in samples), 30)
        self.assertEqual(sum(s[4] for s in samples), 3)


@unittest.skipUnless(os.path.exists(LIB), "libhover.so not built (make -C host)")
class Library(unittest.TestCase):
    def test_runs_and_draws_frames(self):
        lib = ctypes.CDLL(LIB)
        with tempfile.TemporaryDirectory() as tmp:
            self.assertEqual(lib.hv_init(os.path.join(tmp, "save").encode(), 1), 0)
            for _ in range(600):
                lib.hv_tick(-1, 0, 3000, 0, 0)
            buf = ctypes.create_string_buffer(240 * 240 * 3 + 64)
            n = lib.hv_frame_ppm(buf)
            self.assertEqual(n, 172815)
            self.assertTrue(buf.raw.startswith(b"P6\n240 240\n255\n"))
            self.assertEqual(lib.hv_screen(), 1)            # title
            self.assertEqual(lib.hv_brightness(), 80)


if __name__ == "__main__":
    unittest.main()
