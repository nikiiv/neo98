# SPDX-License-Identifier: GPL-2.0-or-later
"""Synthetic logcat and SurfaceFlinger histories, no device or game required."""
import tempfile
import unittest
from pathlib import Path

from intro_summary import details, measure, overlay


class IntroTest(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.path = Path(scratch.name)
        (self.path / "guest.log").write_text(
            "9.800 sample ms=1000 mode=640x480x16\n"
            "10.000 button=1 guest=311,181 exclusive=1\n" +
            "".join(f"{t}.100 sample ms=1000 mode=1280x1024x16\n" for t in range(10, 66)))

    def history(self, until):
        # 50 FPS for 47 seconds then 25 FPS. Include the click, endpoints,
        # a duplicate stamp, one pre-click event, and overlapping dumps.
        stamps = [9980, 10000, 10000] + list(range(10020, 57000, 20)) + list(range(57000, until + 1, 40))
        lines = ["9.99 0.00", "0 9980000000 0", "10.01 0.00"]
        lines += [f"0 {ms * 1000000} 0" for ms in stamps]
        lines.append("65.10 0.00")
        (self.path / "raw").write_text("\n".join(lines))

    def test_idle_tail(self):
        self.history(65000)
        avg, stats = measure(self.path)
        self.assertEqual((avg, stats["low"], stats["intervals"]), (50, 50, 2349))
        avg, stats = measure(self.path, 55)
        self.assertEqual((avg, stats["low"]), (2550 / 55, 25))

    def test_desktop_shortcut_and_previous_round(self):
        self.history(65000)
        log = self.path / "guest.log"
        log.write_text("1.000 button=1 guest=120,84 exclusive=0\n"
                       "2.000 button=1 guest=311,181 exclusive=1\n" + log.read_text())
        self.assertEqual(measure(self.path)[0], 50)
        log.write_text(log.read_text() + "24.000 button=1 guest=311,181 exclusive=1\n")
        with self.assertRaisesRegex(ValueError, "expected one exclusive"):
            measure(self.path)

    def test_child_counters(self):
        self.history(65000)
        log = self.path / "guest.log"
        header = ("9.100 cpu=FEX gpu=Vulkan: test\n"
                  "9.800 sample ms=1000 mode=640x480x16\n"
                  "10.000 button=1 guest=311,181 exclusive=1\n")
        for rate in (0, 49):
            log.write_text(header + "".join(
                f"{t}.100 sample ms=1000 displayed={5 if t == 10 else 51} frames={rate*t} "
                f"draws={490*t} readbacks={49*t} mode=1280x1024x16\n" for t in range(10, 59)))
            _, stats = measure(self.path)
            self.assertEqual(overlay(self.path, 47), "overlay min/median/max=51/51/51 below50=0/46")
            if not rate:
                with self.assertRaisesRegex(ValueError, "check child counters"):
                    details(self.path, 47, stats)
            else:
                self.assertIn("posts=51.00/s guest=49.00/s", details(self.path, 47, stats))
                log.write_text(header + "".join(
                    f"{t}.100 sample ms=1000 displayed=51 frames={rate*t} draws={490*t} "
                    f"merged={980*t} readbacks={49*t} mode=1280x1024x16\n" for t in range(10, 59)))
                self.assertIn("draws=10.0/frame logical=30.0/frame", details(self.path, 47, stats))

    def test_texture_details(self):
        self.history(65000)
        log = self.path / "guest.log"
        log.write_text("9.100 cpu=FEX gpu=Vulkan: test\n"
                       "9.800 sample ms=1000 mode=640x480x16\n"
                       "10.000 button=1 guest=311,181 exclusive=1\n" + "".join(
            f"{t}.090 textures read={t} draws=8 dual=3 add=2 different=4 repeat_other=0\n"
            f"{t}.100 sample ms=1000 frames={2*t} draws={8*t} readbacks={t} mode=1280x1024x16\n"
            for t in range(10, 59)))
        _, stats = measure(self.path)
        self.assertIn("dual=1.50/frame add=1.00/frame different=2.00/frame",
                      details(self.path, 47, stats))
        log.write_text(log.read_text().replace("textures read=21", "textures read=20"))
        with self.assertRaisesRegex(ValueError, "repeated texture"):
            details(self.path, 47, stats)

    def test_overlay_rounding(self):
        self.history(65000)
        log = self.path / "guest.log"
        log.write_text("9.100 cpu=FEX gpu=Vulkan: test\n" + log.read_text().replace(
            "ms=1000", "ms=1010 displayed=50").replace(
            "20.100 sample ms=1010", "20.100 sample ms=1011"))
        self.assertEqual(overlay(self.path, 47), "overlay min/median/max=49/50/50 below50=1/46")

    def test_missing_endpoint(self):
        self.history(57000)
        self.assertEqual(measure(self.path)[0], 50)
        with self.assertRaisesRegex(ValueError, "incomplete layer history"):
            measure(self.path, 55)


if __name__ == "__main__":
    unittest.main()
