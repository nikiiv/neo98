#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Report complete guest intervals after an Android machine restore."""
import argparse
from collections import Counter
import json
from pathlib import Path
import re

from combat_summary import read_dumps, summarize, texture_counts


def intervals(log, limit):
    rows = []
    restored = None
    pipelines = None
    has_bindings = "binding runs=" in log
    has_pipeline = "pipeline loaded=" in log
    fex = None
    has_totals = "fex totals " in log
    work, timers = Counter(), Counter()
    for line in log.splitlines():
        if "state probe rebuilt=1" in line:
            restored = float(line.split()[0])
        if "machine paused=1" in line or "button=" in line or "relative source=" in line:
            raise ValueError("Interrupted replay")
        if "pipeline loaded=" in line:
            if pipelines is not None:
                raise ValueError("Duplicate pipeline totals")
            pipelines = {k: int(v) for k, v in re.findall(r"(\w+)=(\d+)", line.split("pipeline ")[1])}
            if (set(pipelines) != {"loaded", "load_ns", "created", "create_ns", "valid", "hits"} or
                    not pipelines["hits"] <= pipelines["valid"] <= pipelines["created"]):
                raise ValueError("Invalid pipeline totals")
        if "fex totals " in line:
            if fex is not None:
                raise ValueError("Duplicate FEX totals")
            fex = {k: int(v) for k, v in re.findall(r"(\w+)=(\d+)", line.split("fex totals ")[1])}
            if set(fex) != {"compile_ns", "clears", "invalidations", "drops"}:
                raise ValueError("Incomplete FEX totals")
        if "binding runs=" in line:
            match = re.search(r"binding runs=(\d+) commands=(\d+)$", line)
            if not match or "bind_runs" in work:
                raise ValueError("Malformed or duplicate binding counters")
            work["bind_runs"], work["bind_commands"] = map(int, match.groups())
        if "stage " in line:
            match = re.search(r"stage (\w+) n=(\d+) ns=(\d+)", line)
            if match:
                if has_bindings and match[1] == "record_bindings":
                    work["record_calls"] += int(match[2])
                timers[match[1]] += int(match[3])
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
        if has_bindings:
            runs = work.get("bind_runs")
            if (runs is None or runs != work.pop("record_calls", 0) or
                    not runs <= work["bind_commands"] <= 7 * runs):
                raise ValueError("Inconsistent binding counters")
        if has_pipeline:
            if (pipelines is None or
                    (rows and any(v != rows[-1][1][k] for k, v in pipelines.items() if k in ("loaded", "load_ns"))) or
                    (rows and any(v < rows[-1][1][k] for k, v in pipelines.items()))):
                raise ValueError("Missing or inconsistent pipeline totals")
            counts.update(pipelines)
            pipelines = None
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


def first_gap_max(dumps, times, start, end):
    """Worst complete first-interval layer gap. Allow a newly created layer."""
    if dumps[0]["t"] > start or dumps[-1]["t"] < end:
        raise ValueError("Short first interval capture")
    prior = None
    for dump in dumps:
        stamps = dump["stamps"]
        if prior is not None and not prior & stamps:
            raise ValueError("Nonoverlapping early layer history")
        if stamps:
            if prior is None and min(stamps) > start * 1e9 and len(stamps) >= 127:
                raise ValueError("First layer history may have wrapped")
            prior = stamps
        if dump["t"] >= end:
            break
    history = sorted(t for t in times if start <= t / 1e9 < end)
    if len(history) < 2 or max(times) < end * 1e9:
        raise ValueError("Incomplete early layer history")
    return max(b - a for a, b in zip(history, history[1:])) / 1e6


def fex_cpu(log, start, end, frames):
    """Weight each complete report by its own worker CPU clock delta."""
    totals = Counter()
    pc = dispatch = None
    boundary = 0
    for line in log.splitlines():
        if "fexpc dispatcher=" in line:
            if dispatch is not None:
                raise ValueError("Duplicate dispatcher sample")
            dispatch = re.search(r"dispatcher=(\d+) ranges=(\d+) lost=(\d+)$", line)
        if "dxpc cpu_ns=" in line:
            if pc is not None:
                raise ValueError("Duplicate worker sample")
            pc = re.search(r"cpu_ns=(\d+) samples=(\d+) jit_pc=(\d+) blocks=(\d+)$", line)
        if "sample ms=" not in line:
            continue
        boundary += 1
        if boundary > start:
            if not pc or not dispatch:
                raise ValueError("Incomplete FEX CPU report")
            ns, count, jit, blocks = map(int, pc.groups())
            hits, ranges, lost = map(int, dispatch.groups())
            if lost or not min(ns, count, blocks, ranges) or hits + jit > count:
                raise ValueError("Invalid FEX CPU samples")
            totals.update(samples=count, jit_hits=jit, dispatcher_hits=hits,
                          worker_ms=ns / 1e6, jit_ms=ns * jit / count / 1e6,
                          dispatcher_ms=ns * hits / count / 1e6)
        pc = dispatch = None
        if boundary == end:
            return {k: v / frames if k.endswith("_ms") else v for k, v in totals.items()}
    raise ValueError("Short FEX CPU capture")


def report(path, start, end, *, launch_mode=None, pipeline_cache=None):
    if not 1 <= start < end:
        raise ValueError("Skip at least one warmup interval")
    log = (path / "guest.log").read_text()
    # Both boot paths log the desktop resolution. Only the guest startup
    # record distinguishes an Explorer session from a direct executable.
    launches = re.findall(r"guest started mode=(\S+) cpu=(\S+)", log)
    if launch_mode is not None and launches != [(launch_mode, "FEX")]:
        raise ValueError(f"Expected one {launch_mode} FEX launch, found {launches}")
    samples = intervals(log, end)
    if pipeline_cache is not None:
        loaded = samples[0][1].get("loaded")
        if loaded is None or bool(loaded) != (pipeline_cache == "warm"):
            raise ValueError(f"Expected {pipeline_cache} pipeline cache, found loaded={loaded}")
    rows = samples[start-1:]
    result = summarize(path, window=(rows[0][0], rows[-1][0]))
    if "created" in samples[0][1]:
        keys = ("created", "valid", "hits", "create_ns")
        first = samples[0][1]
        pipeline = dict(loaded=first["loaded"], load_ns=first["load_ns"])
        pipeline["first"] = {k: first[k] for k in keys}
        pipeline["total"] = {k: rows[-1][1][k] for k in keys}
        pipeline["window"] = {k: rows[-1][1][k] - rows[0][1][k] for k in keys}
        result["pipeline"] = pipeline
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
    if "fexpc dispatcher=" in log:
        if not frames or "fex" not in result or result["fex"]["clears"]:
            raise ValueError("FEX CPU attribution requires stable code ranges")
        result["fex_cpu"] = fex_cpu(log, start, end, frames)
    if timed:
        result["per_frame"].update({k: v / frames for k, v in work.items() if k != "draws"})
        result["ms"] = {k: v / frames / 1e6 for k, v in timers.items()}
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pipeline-cache", choices=("cold", "warm"),
                        help="Require zero (cold) or positive (warm) driver cache bytes at launch")
    parser.add_argument("--first-gap", action="store_true", help="Include maximum first-sample layer gap")
    parser.add_argument("--start", type=int, default=1)
    parser.add_argument("--end", type=int, default=11)
    parser.add_argument("--launch-mode", choices=("desktop", "direct"),
                        help="Require a single matching FEX guest startup record")
    parser.add_argument("paths", type=Path, nargs="+")
    args = parser.parse_args()
    for folder in args.paths:
        result = report(folder, args.start, args.end, launch_mode=args.launch_mode,
                        pipeline_cache=args.pipeline_cache)
        if args.first_gap:
            log = (folder / "guest.log").read_text()
            restored, = [float(line.split()[0]) for line in log.splitlines() if "state probe rebuilt=1" in line]
            result["first_max_ms"] = first_gap_max(*read_dumps(folder), restored, intervals(log, 1)[0][0])
        print(folder.name, json.dumps(result))
