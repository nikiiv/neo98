#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Summarize combat.py captures. Never infer unique images from layer posts."""
import argparse
from collections import Counter
import json
import math
import re
import statistics
from pathlib import Path


def texture_counts(log, first, last):
    """Match fixed-function observations by completed color download number."""
    result = Counter()
    expected = first + 1
    for line in log.splitlines():
        if "textures read=" not in line:
            continue
        row = {k: int(v) for k, v in re.findall(r"(\w+)=(\d+)", line)}
        serial = row.pop("read", None)
        if serial is None:
            raise ValueError("Invalid texture trace serial")
        if first < serial <= last:
            if serial != expected:
                raise ValueError("Missing or repeated texture trace")
            if not {"draws", "dual", "add", "different", "repeat_other"} <= row.keys():
                raise ValueError("Truncated texture trace")
            expected += 1
            result.update(row)
            result['dual_reads'] += int(row['dual'] > 0)
    if expected != last + 1 or last <= first:
        raise ValueError("Incomplete texture trace")
    return dict(result)


def pacing(times, windows=None):
    # Filter complete gaps, not timestamps. Joining two disjoint stretches
    # would charge the intervening quiet scene to the slowest frames.
    gaps = sorted((b - a) / 1e6 for a, b in zip(times, times[1:])
                  if windows is None or any(lo <= a and b <= hi for lo, hi in windows))
    if not gaps:
        raise ValueError("No complete layer intervals")

    def percentile(p):
        return gaps[math.ceil(p * len(gaps)) - 1]

    return dict(intervals=len(gaps), layer=1000 / statistics.mean(gaps),
                mean=statistics.mean(gaps), median=statistics.median(gaps),
                p90=percentile(.90), p95=percentile(.95), p99=percentile(.99),
                low=1000 / statistics.mean(gaps[-math.ceil(len(gaps) / 100):]),
                variance=statistics.pvariance(gaps),
                over_budget=sum(t > 1000 / 60 + .1 for t in gaps))


def read_dumps(path):
    dumps = []
    times = set()
    for line in (path / "raw").read_text().splitlines():
        if re.fullmatch(r"\d+\.\d+ \d+\.\d+", line):
            dumps.append(dict(t=float(line.split()[0]), threads={}, freq=[], stamps=set()))
        elif re.fullmatch(r"\d+\s+\d+\s+\d+", line):
            ns = int(line.split()[1])
            if 0 < ns < 2**62:
                dumps[-1]["stamps"].add(ns)
                times.add(ns)
        elif line.startswith("VmRSS:"):
            dumps[-1]["rss"] = int(line.split()[1])
        elif line.isdigit():
            dumps[-1]["freq"].append(int(line))
        elif re.fullmatch(r"\s*\d+\s+\d+", line):
            dumps[-1]["gpu"] = tuple(map(int, line.split()))
        elif re.match(r"\d+ \(", line):
            tid, rest = line.split(" ", 1)
            name, stat = rest.rsplit(") ", 1)
            fields = stat.split()
            dumps[-1]["threads"][tid] = (name[1:], int(fields[11]) + int(fields[12]))
    if not dumps:
        raise ValueError("No uptime samples")
    return dumps, times


def summarize(path, *, include_times=False, window=None):
    log = (path / "guest.log").read_text()
    if "cpu=FEX" not in log or "gpu=Vulkan:" not in log:
        raise ValueError("Backend evidence missing")
    dumps, times = read_dumps(path)
    if window is None:
        start = dumps[0]["t"] + 2
        end = start + 30
    else:
        start, end = window
    if start < dumps[0]["t"] or end > dumps[-1]["t"]:
        raise ValueError("Short capture")
    # A newly created layer can report empty histories while Android
    # collects fence timestamps. Require the first real history to reach
    # back past the start and all subsequent histories to overlap.
    histories = dumps
    if window is not None:
        first_valid = next((i for i, d in enumerate(dumps) if d["stamps"]), None)
        if first_valid is None or min(dumps[first_valid]["stamps"]) > start * 1e9:
            raise ValueError("Missing first layer history")
        histories = dumps[first_valid:]
    for a, b in zip(histories, histories[1:]):
        if start <= b["t"] and a["t"] <= end and not a["stamps"] & b["stamps"]:
            raise ValueError("Missing or nonoverlapping layer capture")
    rows = []
    for line in log.splitlines():
        if "sample ms=" in line and start <= float(line.split()[0]) <= end:
            rows.append((float(line.split()[0]), dict(re.findall(r"(\w+)=([\dx]+)", line))))
    if not rows or len({r["mode"] for _, r in rows}) != 1:
        raise ValueError("Missing samples or mixed screen modes")
    first, last = rows[0][0], rows[-1][0]
    duration = last - first
    minimum = 27.8 if window is None else end - start
    if len(rows) < 2 or duration < minimum or any(not 0 < b[0]-a[0] <= 1.2 for a,b in zip(rows,rows[1:])):
        raise ValueError("Gap in measurement log")
    history = sorted(ns for ns in times if start <= ns / 1e9 < end)
    if window is not None and (min(times) > start * 1e9 or max(times) < end * 1e9):
        raise ValueError("Incomplete layer timing")
    out = pacing(history)
    if include_times:
        out["layer_times"] = history
    out.update(mode=rows[0][1]["mode"], seconds=duration,
               posts=sum(int(r["displayed"]) for _,r in rows[1:]) / duration)
    for k in ("frames","draws","readbacks","submits","jit"):
        out[k] = (int(rows[-1][1][k])-int(rows[0][1][k])) / duration
    samples = [d for d in dumps if start <= d["t"] < end]
    if len(samples) < 2:
        raise ValueError("Too few CPU samples")
    a, b = samples[0], samples[-1]
    out["cpu"] = {tid+" "+name:(ticks-a["threads"][tid][1])/(b["t"]-a["t"])
                  for tid,(name,ticks) in b["threads"].items() if tid in a["threads"]}
    out["rss_mb"] = max(d["rss"] for d in samples)/1024
    busy, total = map(sum, zip(*(d.get("gpu", (0, 0)) for d in samples)))
    out["gpu_pct"] = busy * 100 / total if total else None
    out["mhz"] = [statistics.median(core)/1000 for core in zip(*(d["freq"][1:] for d in samples))]
    if out["frames"] <= 0 or out["draws"] <= 0:
        raise ValueError("Inactive guest")
    out["per_frame"] = {k:out[k]/out["frames"] for k in ("draws","readbacks","submits")}
    # Keep draws comparable to older logs (actual Vulkan commands). Use
    # logical draws to match workload even with timing probes compiled out.
    if all("merged" in row for _, row in rows):
        out["merged"] = (int(rows[-1][1]["merged"]) - int(rows[0][1]["merged"])) / duration
        out["per_frame"]["merged"] = out["merged"] / out["frames"]
    out["per_frame"]["logical"] = (out["draws"] + out.get("merged", 0)) / out["frames"]
    return out


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paths", nargs="+", type=Path)
    for path in parser.parse_args().paths:
        result = summarize(path)
        print(path.name, json.dumps(result, default=str))
