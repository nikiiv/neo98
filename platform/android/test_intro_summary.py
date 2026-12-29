# SPDX-License-Identifier: GPL-2.0-or-later
"""Synthetic logcat and SurfaceFlinger histories, no device or game required."""
import tempfile
import unittest
from pathlib import Path

from intro_summary import measure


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

    def test_missing_endpoint(self):
        self.history(57000)
        self.assertEqual(measure(self.path)[0], 50)
        with self.assertRaisesRegex(ValueError, "incomplete layer history"):
            measure(self.path, 55)


if __name__ == "__main__":
    unittest.main()
