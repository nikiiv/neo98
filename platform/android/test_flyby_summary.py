# SPDX-License-Identifier: GPL-2.0-or-later
import unittest
from unittest.mock import Mock

from flyby_summary import CASES, trial


class FlybyTest(unittest.TestCase):
    def setUp(self):
        self.log = ""
        for mode, side, group in CASES:
            commands = 48 if mode == "batched" and group == 240 else 480
            changes = 28800 if group == 1 else 120
            sets = 60 if mode == "fixed" else changes
            self.log += (
                f"flyby={mode} width=1280 height=1024 calls=480 group={group} side={side} "
                f"median=3 p95=4 pixels=1234 checksum={side} commands={commands}\n"
                "stage device n=60 ns=120000000\nstage wait n=60 ns=150000000\n"
                "stage draw n=28800 ns=60000000\nstage convert n=60 ns=90000000\n"
                f"work draws=28800 indexed={0 if mode == 'batched' else 28800} "
                f"pipeline_changes={changes} set_changes={sets} textures={sets} "
                "blend=28800 primitives=57600 other_reads=60 passes=60\n"
                "stage device n=15 ns=60000000\nwork draws=7200\n")

    def read(self, text, disjoint=False):
        path = Mock()
        path.read_text.return_value = text
        return trial(path, not disjoint, disjoint)

    def test_timing(self):
        rows = self.read(self.log)
        self.assertEqual(len(rows), 12)
        self.assertEqual(rows["fixed", 48, 1]["device"], 2)

    def test_reject_wrong_work(self):
        for old, new in (("textures=60", "textures=120"), ("device n=60", "device n=15"),
                         ("commands=48\n", "commands=480\n"), ("group=1 ", "group=240 ")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                self.read(self.log.replace(old, new))

    def test_disjoint_requires_actual_merges(self):
        with self.assertRaises(ValueError):
            self.read(self.log, True)
        merged = "\n".join(line.replace("commands=480", "commands=48")
                           if line.startswith("flyby=batched") else line for line in self.log.splitlines())
        self.assertEqual(len(self.read(merged, True)), 12)
