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


def trial(path, timed, disjoint=False, binding=None):
    rows = {}
    pending = None
    for line in path.read_text().splitlines():
        if line.startswith("flyby="):
            row = dict(item.split("=") for item in line.split())
            mode, size, group = key = row["flyby"], int(row["side"]), int(row["group"])
            commands = 48 if mode == "batched" and (group == 240 or disjoint) else 480
            if (pending or key in rows or key not in CASES or int(row["pixels"]) < 128 or
                    [int(row[k]) for k in ("width", "height", "calls", "commands")] != [1280, 1024, 480, commands]):
                raise ValueError(f"{path}: incomplete or incorrect workload at {key}")
            rows[key] = row
            if timed:
                pending = row
        elif pending:
            stage = re.search(r"stage (\w+) n=(\d+) ns=(\d+)", line)
            counts = STAGES
            if binding:
                counts = dict(STAGES, bindings=480 * 60, pipeline_lookup=480 * 60,
                              record_bindings=commands * 60)
                if "binding runs=" in line:
                    # Each test frame starts one pass, so all four dynamic
                    # values must be set exactly once. Each run binds vertices.
                    changes = commands if group == 1 else 2
                    sets = 1 if mode == "fixed" else changes
                    total = commands + changes + sets + 4
                    if (binding != "reused" or "emitted" in pending or
                            not line.endswith(f"binding runs={commands*60} commands={total*60}")):
                        raise ValueError(f"{path}: wrong binding count at {key}")
                    pending["emitted"] = total
            if stage and stage[1] in counts:
                if int(stage[2]) != counts[stage[1]] or stage[1] in pending:
                    raise ValueError(f"{path}: unexpected {stage[1]} count")
                pending[stage[1]] = int(stage[3]) / 60e6
            if "work draws=" in line:
                work = dict(re.findall(r"(\w+)=(\d+)", line))
                changes = 480 // group
                bindings = 1 if mode == "fixed" else changes
                expected = dict(draws=480, indexed=0 if mode == "batched" else 480,
                                pipeline_changes=changes, set_changes=bindings, blend=480,
                                textures=bindings, primitives=960, other_reads=1, passes=1)
                if binding == "full":
                    pending["emitted"] = commands * 7
                elif binding and "emitted" not in pending:
                    raise ValueError(f"{path}: missing binding counts at {key}")
                if not counts.keys() <= pending.keys() or any(int(work[k]) != n*60 for k, n in expected.items()):
                    raise ValueError(f"{path}: mismatched timing or draw counters at {key}")
                pending = None
    if pending or rows.keys() != set(CASES):
        raise ValueError(f"{path}: incomplete trial")
    return rows


def compare(folder, disjoint=None, paired=False, binding_control=None):
    def series(directory, **options):
        return [trial(path, **options) for path in sorted(directory.glob("trial*.txt"))]

    if binding_control:
        plain = series(folder / "control", timed=True, disjoint=True, binding=binding_control)
        timed = series(folder / "candidate", timed=True, disjoint=True, binding="reused")
    else:
        plain = series(folder / "control", timed=False)
        timed = [] if paired else series(folder / "candidate", timed=True)
    if paired:
        disjoint = folder / "candidate"
    extra = [] if disjoint is None else series(disjoint, timed=False, disjoint=True)
    if len(plain) < 3 or (not paired and len(timed) != len(plain)):
        raise ValueError("Require at least three paired trials")
    if disjoint is not None and len(extra) != len(plain):
        raise ValueError("Incomplete disjoint run")
    for size in (3, 48):
        images = {(r["checksum"], r["pixels"]) for t in plain + timed + extra
                  for (_, side, _), r in t.items() if side == size}
        if len(images) != 1:
            raise ValueError(f"Different output for side {size}")
    if plain[0]["fixed", 3, 1]["checksum"] == plain[0]["fixed", 48, 1]["checksum"]:
        raise ValueError("Changing tile size did not change output")
    if binding_control:
        fields = ("emitted", "pipeline_lookup", "bindings", "record_bindings", "draw", "device", "convert", "median")
        print("mode side group", *(f"{f}_A {f}_B" for f in fields))
        for key in CASES:
            print(*key, *(f"{median(float(t[key][f]) for t in trials):.3f}"
                          for f in fields for trials in (plain, timed)))
        return
    print("mode side group commands plain_ms plain_p95",
          "timed_ms device wait draw convert" if timed else "",
          "new_commands new_ms new_p95" if extra else "")
    for key in CASES:
        def mid(trials, stat):
            return f"{median(float(t[key][stat]) for t in trials):.3f}"

        values = [plain[0][key]["commands"], mid(plain, "median"), mid(plain, "p95")]
        if timed:
            values.extend(mid(timed, stat) for stat in ("median", *STAGES))
        if extra:
            values.extend([extra[0][key]["commands"], mid(extra, "median"), mid(extra, "p95")])
        print(*key, *values)


def fan_sets(folder):
    """Check all paired images against the independent indexed path."""
    cases = list(product(("indexed", "batched"), (3, 48), (1, 2)))
    images, results = {}, {}
    for arm in ("control", "candidate"):
        for i in range(3):
            path = folder / arm / f"trial{i}.txt"
            seen = set()
            for line in path.read_text().splitlines():
                if not line.startswith("flyby="):
                    continue
                row = dict(item.split("=") for item in line.split())
                mode, side, maps = key = row["flyby"], int(row["side"]), int(row["maps"])
                if key in seen or key not in cases:
                    raise ValueError(f"{path}: unexpected workload {key}")
                seen.add(key)
                # 240 dual fans retain their topology. Without descriptor
                # changes in a run the additive half splits every two pairs.
                commands = 480 if mode == "indexed" else 360 if arm == "control" and maps == 2 else 264
                if ([int(row[k]) for k in ("width", "height", "calls", "group", "commands")] !=
                        [1280, 1024, 480, 1, commands]):
                    raise ValueError(f"{path}: incorrect workload at {key}")
                image = row["checksum"], int(row["pixels"])
                if image[1] < 128 or images.setdefault((side, maps), image) != image:
                    raise ValueError(f"{path}: wrong image at {key}")
                results.setdefault((arm, key), []).append(float(row["median"]))
            if seen != set(cases):
                raise ValueError(f"{path}: incomplete fan sweep")
    if len(set(images.values())) != 4:
        raise ValueError("Changing map or size did not change output")
    print("mode side maps control_ms candidate_ms")
    for key in cases:
        print(*key, *(f"{median(results[arm, key]):.3f}" for arm in ("control", "candidate")))


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--fan-sets", action="store_true", help="Compare paired multi-stage descriptor trials")
    mode.add_argument("--paired", action="store_true", help="Compare plain control and plain disjoint candidate")
    mode.add_argument("--disjoint", type=Path, help="Additional plain trials with disjoint fan batching")
    mode.add_argument("--binding-control", choices=("full", "reused"),
                      help="Both arms timed with disjoint batching. Select the control binding policy.")
    args = parser.parse_args()
    if args.fan_sets:
        fan_sets(args.folder)
    else:
        compare(args.folder, args.disjoint, args.paired, args.binding_control)
