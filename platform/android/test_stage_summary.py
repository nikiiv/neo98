# SPDX-License-Identifier: GPL-2.0-or-later
"""Workload selection must not favor either side of a batching experiment."""
from contextlib import redirect_stdout
import io
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from stage_summary import details


class BandTest(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.path = Path(scratch.name)
        (self.path / "raw").write_text("8.0 0.0\n")
        rows = ["10.1 sample ms=1000 frames=22 draws=1100"]
        # The two busy intervals have different durations and frame counts.
        for time, calls, frames, commands in [(11.1, 60000, 72, 6100),
                                              (12.1, 30000, 132, 9100),
                                              (13.2, 58500, 177, 12700)]:
            rows.extend([f"{time} stage draw n={calls} ns=1000000",
                         f"{time} work draws={calls} primitives=100",
                         f"{time} sample ms=1000 frames={frames} draws={commands}"])
        (self.path / "guest.log").write_text("\n".join(rows))

    @patch("stage_summary.summarize")
    def test_select_by_pre_batch_call_rate(self, summarize):
        stamps = [10110, 10130, 10150, 12110, 12130, 12150]
        summarize.return_value = {"layer_times": [t * 1000000 for t in stamps]}
        out = io.StringIO()
        with redirect_stdout(out):
            details(self.path, draw_band=(1150, 1550))
        self.assertIn("selected layer/s 50.00 low 50.00", out.getvalue())
        self.assertIn("intervals 4", out.getvalue())
        self.assertIn("seconds 2.1 guest frames 95", out.getvalue())
        self.assertIn("commands 90.526/frame", out.getvalue())
        self.assertIn("draws 1247.368/frame", out.getvalue())

    @patch("stage_summary.summarize")
    def test_no_matching_work(self, _):
        with redirect_stdout(io.StringIO()), self.assertRaisesRegex(ValueError, "no intervals"):
            details(self.path, draw_band=(2000, 2500))
