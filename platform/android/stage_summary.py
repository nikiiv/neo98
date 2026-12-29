#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Aggregate opt-in stage samples over exactly the marked combat window."""
from collections import Counter
import argparse
import re
from pathlib import Path

from combat_summary import summarize


def details(path):
    summary = summarize(path)
    uptime = (path / "raw").read_text().splitlines()[0].split()[0]
    start = float(uptime) + 2
    timers, totals, work = Counter(), Counter(), Counter()
    samples = []
    first = True
    for line in (path / "guest.log").read_text().splitlines():
        if "sample ms=" in line:
            elapsed = float(line.split()[0]) - start
            if 0 <= elapsed <= 30:
                entry = dict(re.findall(r"(\w+)=(\d+)", line))
                if not first:
                    if not work or not timers:
                        raise ValueError(f"{path}: partial timing record")
                    frames = int(entry["frames"]) - samples[-1]["frames"]
                    if frames <= 0:
                        raise ValueError(f"{path}: stalled guest")
                    print(f"{elapsed:.2f} {frames} {work['draws']/frames:.1f} "
                          f"{work['primitives']/frames:.1f} {work['textures']/frames:.1f} "
                          f"{work['blend']/frames:.1f} {timers['draw']/frames/1e6:.3f} "
                          f"{timers['wait']/frames/1e6:.3f} {timers['convert']/frames/1e6:.3f}")
                    totals.update(timers)
                    for key, value in work.items():
                        totals["count_" + key] += value
                samples.append({k: int(v) for k, v in entry.items()})
                first = False
            timers.clear()
            work.clear()
        elif "stage " in line:
            match = re.search(r"stage (\w+) n=(\d+) ns=(\d+)", line)
            if match:
                timers[match[1]] += int(match[3])
        elif "work draws=" in line or "snapshot distinct=" in line:
            work.update({k: int(v) for k, v in re.findall(r"(\w+)=(\d+)", line)})
    frames = samples[-1]["frames"] - samples[0]["frames"]
    print("seconds", round(summary["seconds"], 3), "guest frames", frames)
    for name in sorted(totals, key=totals.get, reverse=True):
        if name.startswith("count_"):
            print(f"{name[6:]} {totals[name]/frames:.3f}/frame")
        else:
            print(f"{name} {totals[name]/frames/1e6:.3f} ms/frame")
    print("DirectDraw serial changes posted/s", round(totals["count_distinct"] / summary["seconds"], 2))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    print("sec frames draws primitives texture_changes blend draw_ms wait_ms convert_ms")
    details(parser.parse_args().folder)
