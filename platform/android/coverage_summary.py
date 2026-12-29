#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Validate renderer_bench --coverage trials and report milliseconds per picture."""
import argparse
from pathlib import Path
import re
from statistics import median

CASES = [(layout, alpha) for layout in ("small", "spread", "stacked") for alpha in ("0", "1")]
STAGES = {"device": 60, "wait": 60, "convert": 60, "draw": 60 * 1280}


def read_trial(path, timed):
    cases = {}
    row = None
    for line in path.read_text().splitlines():
        if line.startswith("layers="):
            if row is not None:
                raise ValueError(f"{path}: missing measured counters")
            row = dict(field.split("=") for field in line.split())
            key = row["layers"], row["alpha"]
            if (key in cases or int(row["pixels"]) < 128 or
                    [int(row[k]) for k in ("width", "height", "calls", "group", "side")] !=
                    [1280, 1024, 1280, 16, 24]):
                raise ValueError(f"{path}: duplicate, blank or wrong geometry {key}")
            cases[key] = row
            if not timed:
                row = None
        elif row is not None:
            stage = re.search(r"stage (\w+) n=(\d+) ns=(\d+)", line)
            if stage and stage[1] in STAGES:
                name = stage[1]
                if int(stage[2]) != STAGES[name] or name in row:
                    raise ValueError(f"{path}: bad sample count for {name}")
                row[name] = int(stage[3]) / 60e6
            if "work draws=" in line:
                work = dict(field.split("=") for field in line.split("work ", 1)[1].split())
                expected = dict(draws=1280, textured=1280, primitives=1798, textures=80,
                                blend=980 + 32 * int(row["alpha"]), passes=1, other_reads=1)
                if not STAGES.keys() <= row.keys() or any(int(work[k]) != v * 60 for k, v in expected.items()):
                    raise ValueError(f"{path}: missing stage or workload mismatch {key}")
                row = None  # Ignore the next case's warm-up report.
    if row is not None or cases.keys() != set(CASES):
        raise ValueError(f"{path}: incomplete coverage sweep")
    if len({r["checksum"] for r in cases.values()}) != len(CASES):
        raise ValueError(f"{path}: indistinguishable scene signatures")
    return cases


def summarize(directory, timed=False):
    trials = [read_trial(p, timed) for p in sorted(directory.glob("trial*.txt"))]
    if len(trials) < 3 or len({r["commands"] for trial in trials for r in trial.values()}) != 1:
        raise ValueError("Require three trials with constant Vulkan command counts")
    print(directory, "commands/frame", trials[0][CASES[0]]["commands"])
    fields = ["median", "p95"] + (list(STAGES) if timed else [])
    print("layout alpha hash", *fields, "wall_median_range")
    images = {}
    for key in CASES:
        rows = [t[key] for t in trials]
        signatures = {(r["checksum"], r["pixels"]) for r in rows}
        if len(signatures) != 1:
            raise ValueError(f"{key}: inconsistent images")
        images[key] = signatures.pop()
        times = [float(r["median"]) for r in rows]
        print(*key, images[key][0], *(f"{median(float(r[k]) for r in rows):.3f}" for k in fields),
              f"{min(times):.3f}..{max(times):.3f}")
    return images


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("control", type=Path)
    parser.add_argument("--timed", type=Path, help="Same device and build with Android stage timers")
    args = parser.parse_args()
    control = summarize(args.control)
    if args.timed and summarize(args.timed, True) != control:
        parser.error("Timed output differs from control")
