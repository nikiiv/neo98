# SPDX-License-Identifier: GPL-2.0-or-later
import unittest
from unittest.mock import Mock

from coverage_summary import CASES, read_trial


class CoverageTest(unittest.TestCase):
    def setUp(self):
        self.log = "".join(
            f"layers={layout} alpha={alpha} width=1280 height=1024 calls=1280 group=16 side=24 "
            f"median=8 p95=9 pixels=1024 checksum={i} commands=156\n"
            "stage device n=60 ns=90000000\nstage wait n=60 ns=120000000\n"
            "stage convert n=60 ns=180000000\nstage draw n=76800 ns=100000000\n"
            f"work draws=76800 textured=76800 primitives=107880 textures=4800 "
            f"blend={58800 + int(alpha)*1920} passes=60 other_reads=60\n"
            "stage device n=15 ns=70000000\nwork draws=19200\n"
            for i, (layout, alpha) in enumerate(CASES))

    def read(self, text):
        path = Mock()
        path.read_text.return_value = text
        return read_trial(path, timed=True)

    def test_isolate_measured_reports(self):
        rows = self.read(self.log)
        self.assertEqual([r["device"] for r in rows.values()], [1.5] * 6)

    def test_reject_incomplete_or_degenerate(self):
        for old, new in [("checksum=5", "checksum=4"), ("device n=60", "device n=15"),
                         ("textures=4800", "textures=4000"), ("spread", "stacked")]:
            with self.subTest(old=old), self.assertRaises(ValueError):
                self.read(self.log.replace(old, new))
