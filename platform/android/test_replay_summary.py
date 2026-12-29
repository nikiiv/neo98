# SPDX-License-Identifier: GPL-2.0-or-later
import unittest
import tempfile
from pathlib import Path

from combat_summary import texture_counts
from replay_summary import fex_cpu, first_gap_max, intervals, report


class ReplayTest(unittest.TestCase):
    def setUp(self):
        self.log = """11.0 state probe rebuilt=1
12.0 sample ms=1000 displayed=40 frames=1040 mode=1280x1024x16
13.0 topology lists=0 fans=2 strips=420 points=0 lines=0 line_strips=3 same_bindings=390
13.0 stage draw n=239 ns=100
13.0 snapshot distinct=41 repeats=2 replaced=0
13.0 sample ms=1000 displayed=43 frames=1081 mode=1280x1024x16
14.0 sample ms=1000 displayed=60 frames=1141 mode=1280x1024x16"""

    def test_warmup_and_repeats(self):
        a, b, c = intervals(self.log, 3)
        self.assertEqual(b[1]["frames"] - a[1]["frames"], 41)
        self.assertEqual(b[1]["displayed"], 43)
        self.assertEqual(b[2]["repeats"], 2)
        self.assertEqual(b[3]["draw"], 100)
        self.assertFalse(c[3])

    def test_worker_cpu_weighting(self):
        log = """sample ms=1000
fexpc dispatcher=1 ranges=2 lost=0
dxpc cpu_ns=100000000 samples=10 jit_pc=4 blocks=50
sample ms=1000
fexpc dispatcher=2 ranges=2 lost=0
dxpc cpu_ns=400000000 samples=20 jit_pc=1 blocks=60
sample ms=1000"""
        self.assertEqual(fex_cpu(log, 1, 3, 100), dict(samples=30, jit_hits=5, dispatcher_hits=3,
                                                       worker_ms=5, jit_ms=.6, dispatcher_ms=.5))
        for old, new in (("lost=0", "lost=2"), ("jit_pc=4", "jit_pc=10"),
                         ("ranges=2", "ranges=0"), ("dxpc", "missing")):
            with self.assertRaises(ValueError):
                fex_cpu(log.replace(old, new, 1), 1, 3, 100)

    def test_pipeline_totals(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)
            lines, _ = self._capture(path)
            log = lines[:2]
            for i, line in enumerate(lines[2:], 1):
                log.extend([f"pipeline loaded=32 created={i} valid={i} hits=1 create_ns={i * 50} load_ns=12", line])
            (path / "guest.log").write_text("\n".join(log))
            pipeline = report(path, 1, 3, pipeline_cache="warm")["pipeline"]
            with self.assertRaisesRegex(ValueError, "cold pipeline cache"):
                report(path, 1, 3, pipeline_cache="cold")
            self.assertEqual(pipeline["first"]["create_ns"], 50)
            self.assertEqual(pipeline["window"]["create_ns"], 100)
            self.assertEqual(pipeline["total"]["created"], 3)
            for bad in ("", log[4].replace("hits=1", "hits=3"), log[4].replace("loaded=32", "loaded=0"),
                        log[4].replace("create_ns=100", "create_ns=20"), log[4] + "\n" + log[4]):
                log[4] = bad
                with self.assertRaisesRegex(ValueError, "pipeline"):
                    intervals("\n".join(log), 3)

    def test_first_gap(self):
        times = {990000000, 1040000000, 1130000000, 1200000000, 2050000000}
        dumps = [{"t": .9, "stamps": set()}, {"t": 1.5, "stamps": {1040000000, 1130000000}},
                 {"t": 2.1, "stamps": times}]
        self.assertEqual(first_gap_max(dumps, times, 1, 2), 90)
        dumps[-1]["stamps"] = {2050000000}
        with self.assertRaisesRegex(ValueError, "Nonoverlapping"):
            first_gap_max(dumps, times, 1, 2)

    def test_binding_counts(self):
        row = "13.0 binding runs=3 commands=11\n13.0 stage record_bindings n=3 ns=50\n"
        log = self.log.replace("12.0 sample", row.replace("13.0", "12.0") + "12.0 sample")
        log = log.replace("13.0 topology", row + "13.0 topology")
        self.assertEqual(intervals(log, 2)[1][2]["bind_commands"], 11)
        for bad in (log.replace("commands=11", "commands=22"), log.replace("n=3 ", "n=4 "),
                    log.replace(row, ""), log.replace(row, row + row)):
            with self.assertRaisesRegex(ValueError, "binding"):
                intervals(bad, 2)

    def test_topology_attribution(self):
        a, b, c = intervals(self.log, 3)
        self.assertEqual(b[2]["strips"], 420)
        self.assertEqual(b[2]["line_strips"], 3)
        self.assertEqual(b[2]["same_bindings"], 390)
        self.assertNotIn("strips", a[2])
        self.assertNotIn("strips", c[2])

    def _capture(self, path):
        lines = ["cpu=FEX gpu=Vulkan: test", "11.0 state probe rebuilt=1"]
        for i in range(3):
            lines.append(f"{12+i}.0 sample ms=1000 displayed=40 frames={100+i*40} draws={20+i} "
                         f"readbacks={i} submits={i} jit={i} mode=1280x1024x16")
        (path / "guest.log").write_text("\n".join(lines))
        raw = ["11.90 10.00"]
        for i in range(3):
            raw.append(f"{12+i}.20 10.00")
            raw.append("VmRSS: 512 kB")
            for t in range(119 + i * 10, 132 + i * 10):
                raw.append(f"0 {t * 100000000} 0")
        (path / "raw").write_text("\n".join(raw))
        return lines, raw

    def test_fex_cumulative_totals(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)
            lines, _ = self._capture(path)
            totals = [f"fex totals compile_ns={i * 4000000} clears=1 invalidations={i} drops=0"
                      for i in range(1, 4)]
            start = ["FEX maxinst=128"] + lines[:2]
            for i, line in enumerate(lines[2:]):
                start.extend([totals[i], line])
            log = "\n".join(start)
            (path / "guest.log").write_text(log)
            self.assertEqual(report(path, 1, 3)["fex"], {
                "maxinst": 128, "jit": 2, "compile_ns": 8000000, "compile_ms_per_frame": .1,
                "clears": 0, "invalidations": 2, "drops": 0})
            for bad in (log.replace(totals[1], ""), log.replace(totals[2], totals[0]),
                        log.replace("drops=0", ""), log.replace("FEX maxinst=128", ""),
                        log.replace(totals[0], totals[0] + "\n" + totals[0])):
                (path / "guest.log").write_text(bad)
                with self.assertRaisesRegex(ValueError, "FEX"):
                    report(path, 1, 3)

    def test_cold_cache_requires_explicit_zero(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)
            lines, _ = self._capture(path)
            with self.assertRaisesRegex(ValueError, "cold pipeline cache"):
                report(path, 1, 3, pipeline_cache="cold")
            stats = "pipeline loaded=0 created=3 valid=3 hits=2 create_ns=100 load_ns=12"
            log = lines[:2] + [item for line in lines[2:] for item in (stats, line)]
            (path / "guest.log").write_text("\n".join(log))
            self.assertEqual(report(path, 1, 3, pipeline_cache="cold")["pipeline"]["loaded"], 0)
            with self.assertRaisesRegex(ValueError, "warm pipeline cache"):
                report(path, 1, 3, pipeline_cache="warm")

    def test_nested_compilation_overcount(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)
            lines, _ = self._capture(path)
            log = ["FEX maxinst=300", *lines[:2]]
            for i, line in enumerate(lines[2:]):
                log.extend(["snapshot distinct=40", "work draws=1", "stage compile n=1 ns=100",
                            f"fex totals compile_ns={100 * i} clears=0 invalidations=0 drops=0", line])
            (path / "guest.log").write_text("\n".join(log))
            self.assertEqual(report(path, 1, 3)["fex"]["compile_ns"], 200)
            (path / "guest.log").write_text("\n".join(log).replace("n=1 ns=100", "n=1 ns=200"))
            with self.assertRaisesRegex(ValueError, "cumulative timer"):
                report(path, 1, 3)

    def test_launch_mode(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)
            lines, _ = self._capture(path)
            with self.assertRaisesRegex(ValueError, "Expected one desktop"):
                report(path, 1, 3, launch_mode="desktop")
            for mode in ("desktop", "direct"):
                startup = f"desktop=1280x1024x32\nguest started mode={mode} cpu=FEX\n"
                (path / "guest.log").write_text(startup + "\n".join(lines))
                self.assertEqual(report(path, 1, 3, launch_mode=mode)["launch_mode"], mode)
                other = "direct" if mode == "desktop" else "desktop"
                with self.assertRaisesRegex(ValueError, "Expected one"):
                    report(path, 1, 3, launch_mode=other)
                (path / "guest.log").write_text(startup * 2 + "\n".join(lines))
                with self.assertRaisesRegex(ValueError, "Expected one"):
                    report(path, 1, 3, launch_mode=mode)

    def test_late_layer_history(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)
            _, raw = self._capture(path)
            self.assertEqual(report(path, 1, 3)["frames"], 40)
            raw.remove("0 11900000000 0")
            raw.remove("0 12000000000 0")
            (path / "raw").write_text("\n".join(raw))
            with self.assertRaisesRegex(ValueError, "first layer"):
                report(path, 1, 3)

    def test_texture_trace_boundaries(self):
        fields = "dual=1 add=1 different=2 repeat_other=0"
        log = "\n".join(f"textures read={i} draws={i} {fields}" for i in range(1, 6))
        self.assertEqual(texture_counts(log, 1, 4), {
            "draws": 9, "dual": 3, "add": 3, "different": 6, "repeat_other": 0, "dual_reads": 3})
        for bad in (log.replace("read=3", "read=2"), log.replace("read=3", "skip=3"),
                    log.split("textures read=4")[0], log.replace("repeat_other=0", "")):
            with self.assertRaises(ValueError):
                texture_counts(bad, 1, 4)

    def test_invalid_capture(self):
        for old, new in (("rebuilt=1", "rebuilt=0"), ("13.0 sample", "13.5 sample"),
                         ("1280x1024", "640x480"), ("stage draw", "machine paused=1")):
            with self.assertRaises(ValueError):
                intervals(self.log.replace(old, new), 3)
        with self.assertRaises(ValueError):
            intervals(self.log, 4)
