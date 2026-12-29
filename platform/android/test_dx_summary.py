# SPDX-License-Identifier: GPL-2.0-or-later
"""Synthetic CPU samples in and outside the 47-second capture."""
from contextlib import redirect_stdout
import io
from pathlib import Path
import tempfile
import unittest

from dx_summary import summarize


class SampleTest(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.path = Path(scratch.name)
        rows = ["9.100 cpu=FEX gpu=Vulkan: test", "9.800 sample ms=1000 mode=640x480x16",
                "10.000 button=1 guest=311,181 exclusive=1"]
        for t in range(10, 59):
            rows.extend([f"{t}.099 dxcache clears=0",
                         f"{t}.099 dxpc cpu_ns=500000000 samples=120 jit_pc=10 blocks=24",
                         f"{t}.099 dxhit ddraw.dll 4", f"{t}.099 dxhit OTHER 6",
                         f"{t}.099 dxdp packets=80", f"{t}.099 dxcom table=1000 m5=50 m6=50 m25=90",
                         f"{t}.100 sample ms=1000 frames={50*t} draws={90*t} readbacks={50*t} mode=1280x1024x16"])
        self.log = self.path / "guest.log"
        self.log.write_text("\n".join(rows))
        (self.path / "raw").write_text("9.99 0.00\n10.01 0.00\n" +
            "".join(f"0 {ms * 1000000} 0\n" for ms in range(9980, 58000, 20)) + "58.1 0.00\n")
        self.output = io.StringIO()
        out = redirect_stdout(self.output)
        out.__enter__()
        self.addCleanup(out.__exit__, None, None, None)

    def test_denominator(self):
        totals, modules, methods = summarize(self.path)
        self.assertEqual(totals["samples"], 46 * 120)
        self.assertEqual(modules["DDRAW.DLL"], 46 * 4)
        self.assertEqual(methods["1000", "m25"], 46 * 90)
        self.assertIn("DX=0.333 ms/f", self.output.getvalue())

    def test_sdk_slots(self):
        summarize(self.path, "1000")
        self.assertIn("DrawPrimitive 4140 1.800/frame", self.output.getvalue())
        with self.assertRaisesRegex(ValueError, "no matching device"):
            summarize(self.path, "2000")

    def test_missing_hits(self):
        self.log.write_text(self.log.read_text().replace("dxhit OTHER 6", "dxhit OTHER 5"))
        with self.assertRaisesRegex(ValueError, "corrupt"):
            summarize(self.path)

    def test_cache_reset(self):
        self.log.write_text(self.log.read_text().replace("25.099 dxcache clears=0", "25.099 dxcache clears=1"))
        with self.assertRaisesRegex(ValueError, "cache recycled"):
            summarize(self.path)


if __name__ == "__main__":
    unittest.main()
