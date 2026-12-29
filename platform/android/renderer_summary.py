#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Compare matching Vulkan probes and reject different final surfaces."""
import argparse
import statistics
from pathlib import Path


def runs(directory, target_only=False, dense=False):
    trials = []
    for path in sorted(directory.glob("trial*.txt")):
        cases = {}
        for line in path.read_text().splitlines():
            if not line.startswith("width="):
                continue
            row = dict(field.split("=", 1) for field in line.split())
            key = tuple(int(row[k]) for k in ("width", "height", "calls", "group", "side"))
            if key in cases or int(row["pixels"]) < 128:
                raise ValueError(f"{path}: duplicate or blank case {key}")
            cases[key] = row
        sizes = {(1280, 1024)} if target_only else {(640, 480), (800, 600), (1024, 768), (1280, 1024)}
        if dense:
            expected = {(w, h, n, 64, s) for w, h in sizes for n in (550, 850, 1250, 2000) for s in (24, 96)}
            if cases.keys() != expected:
                raise ValueError(f"{path}: incomplete dense sweep")
        elif {key[:2] for key in cases} != sizes or len(cases) != 6 * len(sizes):
            raise ValueError(f"{path}: incomplete sweep")
        trials.append(cases)
    if len(trials) < 3:
        raise ValueError("Require at least three fresh processes per build")
    return trials


def compare(control, variant):
    keys = control[0].keys()
    if any(t.keys() != keys for t in control + variant):
        raise ValueError("Different case sets")
    for key in keys:
        images = {(t[key]["checksum"], t[key]["pixels"]) for t in control + variant}
        if len(images) != 1:
            raise ValueError(f"Inconsistent final images at {key}")
        def timing(trials, stat):
            return statistics.median(float(t[key][stat]) for t in trials)
        before = timing(control, "median")
        after = timing(variant, "median")
        print(*key, f"{before:.3f} {after:.3f} {100 * (after / before - 1):+.2f}% "
              f"{timing(control, 'p95'):.3f} {timing(variant, 'p95'):.3f}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("control", type=Path)
    parser.add_argument("variant", type=Path)
    parser.add_argument("--1280", action="store_true", dest="target_only", help="Expect only 1280x1024")
    parser.add_argument("--dense", action="store_true")
    opts = parser.parse_args()
    print("width height draws group side before_ms after_ms change p95_before_ms p95_after_ms")
    compare(runs(opts.control, opts.target_only, opts.dense), runs(opts.variant, opts.target_only, opts.dense))
