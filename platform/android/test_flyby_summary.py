# SPDX-License-Identifier: GPL-2.0-or-later
import unittest
from unittest.mock import Mock

from flyby_summary import CASES, fan_sets, trial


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

    def test_binding_changes(self):
        rows = []
        for line in self.log.splitlines():
            if line.startswith("flyby="):
                mode, group = (line.split()[i].split("=")[1] for i in (0, 4))
                runs = 48 if mode == "batched" else 480
                changes = runs if group == "1" else 2
                sets = 1 if mode == "fixed" else changes
                rows.extend([line.replace("commands=480", f"commands={runs}"),
                             "stage pipeline_lookup n=28800 ns=100", "stage bindings n=28800 ns=200",
                             f"binding runs={runs*60} commands={(runs+changes+sets+4)*60}",
                             f"stage record_bindings n={runs*60} ns=100"])
            else:
                rows.append(line)
        path = Mock()
        path.read_text.return_value = "\n".join(rows)
        data = trial(path, timed=True, disjoint=True, binding="reused")
        self.assertEqual(data["batched", 3, 1]["emitted"], 148)
        self.assertEqual(data["fixed", 48, 240]["emitted"], 487)
        path.read_text.return_value = "\n".join(rows).replace("commands=8880", "commands=8881")
        with self.assertRaisesRegex(ValueError, "binding count"):
            trial(path, timed=True, disjoint=True, binding="reused")

    def test_disjoint_requires_actual_merges(self):
        with self.assertRaises(ValueError):
            self.read(self.log, True)
        merged = "\n".join(line.replace("commands=480", "commands=48")
                           if line.startswith("flyby=batched") else line for line in self.log.splitlines())
        self.assertEqual(len(self.read(merged, True)), 12)

    def test_map_sweep_rejects_stale_descriptor_and_missing_merges(self):
        from pathlib import Path
        from tempfile import TemporaryDirectory
        from unittest.mock import patch

        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            for arm in ("control", "candidate"):
                (root / arm).mkdir()
                lines = []
                for mode in ("batched", "indexed"):
                    for side in (3, 48):
                        for maps in (1, 2):
                            commands = 360 if arm == "control" and maps == 2 else 264
                            lines.append(f"flyby={mode} maps={maps} side={side} width=1280 height=1024 "
                                         f"calls=480 group=1 median=3 pixels=1234 checksum={side}-{maps} "
                                         f"commands={480 if mode == 'indexed' else commands}")
                for i in range(3):
                    path = root / arm / f"trial{i}.txt"
                    path.write_text("\n".join(lines))
            with patch("builtins.print"):
                fan_sets(root)
            data = path.read_text()
            for old, new in (("checksum=3-2", "checksum=3-1"), ("commands=264", "commands=360")):
                path.write_text(data.replace(old, new, 1))
                with self.assertRaises(ValueError):
                    fan_sets(root)
