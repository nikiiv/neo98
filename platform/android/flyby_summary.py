#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Validate paired plain/timed --flyby sweeps on a single GPU."""
from argparse import ArgumentParser
from itertools import product
from pathlib import Path
import re
from statistics import median

CASES = list(product(("indexed", "fixed", "batched"), (3, 48), (1, 240)))
STAGES = dict(device=60, wait=60, draw=480 * 60, convert=60)


def trial(path, timed):
    rows = {}
    pending = None
    for line in path.read_text().splitlines():
        if line.startswith("flyby="):
            row = dict(item.split("=") for item in line.split())
            mode, size, group = key = row["flyby"], int(row["side"]), int(row["group"])
            commands = 48 if mode == "batched" and group == 240 else 480
            if (pending or key in rows or key not in CASES or int(row["pixels"]) < 128 or
                    [int(row[k]) for k in ("width", "height", "calls", "commands")] != [1280, 1024, 480, commands]):
                raise ValueError(f"{path}: incomplete or incorrect workload at {key}")
            rows[key] = row
            if timed:
                pending = row
        elif pending:
            stage = re.search(r"stage (\w+) n=(\d+) ns=(\d+)", line)
            if stage and stage[1] in STAGES:
                if int(stage[2]) != STAGES[stage[1]] or stage[1] in pending:
                    raise ValueError(f"{path}: unexpected {stage[1]} count")
                pending[stage[1]] = int(stage[3]) / 60e6
            if "work draws=" in line:
                work = dict(re.findall(r"(\w+)=(\d+)", line))
                changes = 480 // group
                bindings = 1 if mode == "fixed" else changes
                expected = dict(draws=480, indexed=0 if mode == "batched" else 480,
                                pipeline_changes=changes, set_changes=bindings, blend=480,
                                textures=bindings, primitives=960, other_reads=1, passes=1)
                if not STAGES.keys() <= pending.keys() or any(int(work[k]) != n*60 for k, n in expected.items()):
                    raise ValueError(f"{path}: mismatched timing or draw counters at {key}")
                pending = None
    if pending or rows.keys() != set(CASES):
        raise ValueError(f"{path}: incomplete trial")
    return rows


def compare(folder):
    plain, timed = [[trial(path, name == "candidate") for path in sorted((folder / name).glob("trial*.txt"))]
                    for name in ("control", "candidate")]
    if len(plain) != len(timed) or len(plain) < 3:
        raise ValueError("Require at least three paired trials")
    for size in (3, 48):
        images = {(r["checksum"], r["pixels"]) for t in plain + timed
                  for (_, side, _), r in t.items() if side == size}
        if len(images) != 1:
            raise ValueError(f"Different output for side {size}")
    if plain[0]["fixed", 3, 1]["checksum"] == plain[0]["fixed", 48, 1]["checksum"]:
        raise ValueError("Changing tile size did not change output")
    print("mode side group commands plain_ms plain_p95 timed_ms device wait draw convert")
    for key in CASES:
        def mid(trials, stat):
            return f"{median(float(t[key][stat]) for t in trials):.3f}"
        print(*key, plain[0][key]["commands"], mid(plain, "median"), mid(plain, "p95"),
              mid(timed, "median"), *(mid(timed, stat) for stat in STAGES))


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    compare(parser.parse_args().folder)
