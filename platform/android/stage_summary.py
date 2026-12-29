#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Aggregate complete timing samples inside a combat or introduction window."""
from collections import Counter
import argparse
import re
from pathlib import Path

from combat_summary import pacing, summarize
from intro_summary import INTRO_SECONDS, window


def details(path, intro=False, duration=INTRO_SECONDS, draw_band=None):
    if intro:
        start, end = window(path, duration)
        start, end = start / 1e9, end / 1e9
    else:
        combat = summarize(path, include_times=draw_band is not None)
        start = float((path / "raw").read_text().split()[0]) + 2
        end = start + 30
    timers, totals, work = Counter(), Counter(), Counter()
    samples = []
    first = True
    windows = []
    selected_frames = 0
    seconds = 0.0
    for line in (path / "guest.log").read_text().splitlines():
        if "sample ms=" in line:
            stamp = float(line.split()[0])
            if start <= stamp < end:
                elapsed = stamp - start
                if not first and stamp - last_stamp > 1.2:
                    raise ValueError(f"{path}: missing interval")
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
                    # Select by input calls, never by emitted commands or FPS.
                    if draw_band is None or draw_band[0] <= work["draws"] / frames <= draw_band[1]:
                        if windows and windows[-1][1] == last_stamp:
                            windows[-1] = (windows[-1][0], stamp)
                        else:
                            windows.append((last_stamp, stamp))
                        seconds += stamp - last_stamp
                        selected_frames += frames
                        totals.update(timers)
                        totals["count_commands"] += int(entry["draws"]) - samples[-1]["draws"]
                        for key, value in work.items():
                            totals["count_" + key] += value
                last_stamp = stamp
                samples.append({k: int(v) for k, v in entry.items()})
                first = False
            timers.clear()
            work.clear()
        elif "stage " in line:
            match = re.search(r"stage (\w+) n=(\d+) ns=(\d+)", line)
            if match:
                timers[match[1]] += int(match[3])
        elif any(tag in line for tag in ("work draws=", "snapshot distinct=", "reuse full_clears=", "topology lists=")):
            work.update({k: int(v) for k, v in re.findall(r"(\w+)=(\d+)", line)})
    if len(samples) < 2:
        raise ValueError(f"{path}: insufficient samples")
    if not selected_frames:
        raise ValueError(f"{path}: no intervals in requested draw band")
    if draw_band is not None and not intro:
        spans = [(round(a * 1e9), round(b * 1e9)) for a, b in windows]
        stats = pacing(combat["layer_times"], spans)
        print(f"selected layer/s {stats['layer']:.2f} low {stats['low']:.2f} "
              f"p95 {stats['p95']:.2f} p99 {stats['p99']:.2f} intervals {stats['intervals']}")
    frames = selected_frames
    print("guest updates/s", round(frames / seconds, 2))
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
    parser.add_argument("--draw-band", type=int, nargs=2, metavar=("MIN", "MAX"),
                        help="Restrict totals to intervals with this many input draws per guest update")
    args = parser.parse_args()
    if args.seconds and not args.intro:
        parser.error("--seconds requires --intro")
    print("sec frames draws primitives texture_changes blend draw_ms wait_ms convert_ms")
    details(args.folder, args.intro, args.seconds or INTRO_SECONDS, args.draw_band)
