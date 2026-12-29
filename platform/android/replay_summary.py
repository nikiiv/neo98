#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Report complete guest intervals after an Android machine restore."""
import argparse
from collections import Counter
import json
from pathlib import Path
import re

from combat_summary import summarize, texture_counts


def intervals(log, limit):
    rows = []
    restored = None
    fex = None
    has_totals = "fex totals " in log
    work, timers = Counter(), Counter()
    for line in log.splitlines():
        if "state probe rebuilt=1" in line:
            restored = float(line.split()[0])
        if "machine paused=1" in line or "button=" in line or "relative source=" in line:
            raise ValueError("Interrupted replay")
        if "fex totals " in line:
            if fex is not None:
                raise ValueError("Duplicate FEX totals")
            fex = {k: int(v) for k, v in re.findall(r"(\w+)=(\d+)", line.split("fex totals ")[1])}
            if set(fex) != {"compile_ns", "clears", "invalidations", "drops"}:
                raise ValueError("Incomplete FEX totals")
        if "stage " in line:
            match = re.search(r"stage (\w+) n=\d+ ns=(\d+)", line)
            if match:
                timers[match[1]] += int(match[2])
        if any(tag in line for tag in ("work draws=", "snapshot distinct=", "reuse full_clears=",
                                        "topology lists=")):
            work.update({k: int(v) for k, v in re.findall(r"(\w+)=(\d+)", line)})
        if "sample ms=" not in line:
            continue
        stamp = float(line.split()[0])
        last = rows[-1][0] if rows else restored
        if last is None or not .97 <= stamp - last <= 1.2 or "mode=1280x1024x16" not in line:
            raise ValueError("Missing or irregular 1280x1024 replay sample")
        counts = {k: int(v) for k, v in re.findall(r"(\w+)=(\d+)", line)}
        if has_totals:
            if fex is None or (rows and any(v < rows[-1][1][k] for k, v in fex.items())):
                raise ValueError("Missing or decreasing FEX totals")
            counts.update(fex)
            fex = None
        rows.append((stamp, counts, work, timers))
        if len(rows) == limit:
            return rows
        work, timers = Counter(), Counter()
    raise ValueError("Short replay")


def report(path, start, end, *, launch_mode=None):
    if not 1 <= start < end:
        raise ValueError("Skip at least one warmup interval")
    log = (path / "guest.log").read_text()
    # Both boot paths log the desktop resolution. Only the guest startup
    # record distinguishes an Explorer session from a direct executable.
    launches = re.findall(r"guest started mode=(\S+) cpu=(\S+)", log)
    if launch_mode is not None and launches != [(launch_mode, "FEX")]:
        raise ValueError(f"Expected one {launch_mode} FEX launch, found {launches}")
    rows = intervals(log, end)[start-1:]
    result = summarize(path, window=(rows[0][0], rows[-1][0]))
    if len(launches) == 1:
        result["launch_mode"] = launches[0][0]
    if "textures read=" in log:
        result["textures"] = texture_counts(log, rows[0][1]["readbacks"], rows[-1][1]["readbacks"])
    work, timers = Counter(), Counter()
    frames = rows[-1][1]["frames"] - rows[0][1]["frames"]
    if "compile_ns" in rows[0][1]:
        limits = re.findall(r"FEX maxinst=(\d+)", log)
        if len(limits) != 1:
            raise ValueError("Expected one FEX instruction limit")
        keys = ("jit", "compile_ns", "clears", "invalidations", "drops")
        result["fex"] = {k: rows[-1][1][k] - rows[0][1][k] for k in keys}
        result["fex"]["maxinst"] = int(limits[0])
    result["guest_counts"] = []
    timed = any(t for _, _, _, t in rows[1:])
    for a, b in zip(rows, rows[1:]):
        if timed and (not b[3] or "distinct" not in b[2] or "draws" not in b[2]):
            raise ValueError("Incomplete timing counters")
        if timed and "fex" in result and b[3].get("compile") != b[1]["compile_ns"] - a[1]["compile_ns"]:
            raise ValueError("FEX compilation stage disagrees with cumulative timer")
        result["guest_counts"].append(b[1]["frames"] - a[1]["frames"])
        work.update(b[2])
        timers.update(b[3])
    if "fex" in result:
        result["fex"]["compile_ms_per_frame"] = result["fex"]["compile_ns"] / frames / 1e6
    if timed:
        result["per_frame"].update({k: v / frames for k, v in work.items() if k != "draws"})
        result["ms"] = {k: v / frames / 1e6 for k, v in timers.items()}
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--start", type=int, default=1)
    parser.add_argument("--end", type=int, default=11)
    parser.add_argument("--launch-mode", choices=("desktop", "direct"),
                        help="Require a single matching FEX guest startup record")
    parser.add_argument("paths", type=Path, nargs="+")
    args = parser.parse_args()
    for folder in args.paths:
        print(folder.name, json.dumps(report(folder, args.start, args.end, launch_mode=args.launch_mode)))
