#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Aggregate complete timing samples inside a combat or introduction window."""
from collections import Counter
import argparse
import re
from pathlib import Path

from combat_summary import summarize
from intro_summary import INTRO_SECONDS, window


def details(path, intro=False, duration=INTRO_SECONDS):
    if intro:
        start, end = window(path, duration)
        start, end = start / 1e9, end / 1e9
    else:
        summarize(path)
        start = float((path / "raw").read_text().split()[0]) + 2
        end = start + 30
    timers, totals, work = Counter(), Counter(), Counter()
    samples = []
    first = True
    for line in (path / "guest.log").read_text().splitlines():
        if "sample ms=" in line:
            stamp = float(line.split()[0])
            if start <= stamp < end:
                elapsed = stamp - start
                if first:
                    first_stamp = stamp
                elif stamp - last_stamp > 1.2:
                    raise ValueError(f"{path}: missing interval")
                last_stamp = stamp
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
        elif "work draws=" in line or "snapshot distinct=" in line or "reuse full_clears=" in line:
            work.update({k: int(v) for k, v in re.findall(r"(\w+)=(\d+)", line)})
    if len(samples) < 2:
        raise ValueError(f"{path}: insufficient samples")
    seconds = last_stamp - first_stamp
    frames = samples[-1]["frames"] - samples[0]["frames"]
    print("seconds", round(seconds, 3), "guest frames", frames)
    for name in sorted(totals, key=totals.get, reverse=True):
        if name.startswith("count_"):
            print(f"{name[6:]} {totals[name]/frames:.3f}/frame")
        else:
            print(f"{name} {totals[name]/frames/1e6:.3f} ms/frame")
    print("DirectDraw serial changes posted/s", round(totals["count_distinct"] / seconds, 2))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--intro", action="store_true", help="Measure from the title press")
    parser.add_argument("--seconds", type=int, choices=(INTRO_SECONDS, 55),
                        help="Intro only, default 47 s (55 reproduces EXP-011)")
    args = parser.parse_args()
    if args.seconds and not args.intro:
        parser.error("--seconds requires --intro")
    print("sec frames draws primitives texture_changes blend draw_ms wait_ms convert_ms")
    details(args.folder, args.intro, args.seconds or INTRO_SECONDS)
