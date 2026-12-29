#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Count S9 layer presentations during the first 55 s after Instant Action."""
import argparse
import re
import statistics
from pathlib import Path


def fps(path):
    log = (path / "guest.log").read_text().splitlines()
    presses = [line for line in log if "button=1 guest=" in line]
    if len(presses) != 1 or "exclusive=1" not in presses[0]:
        raise ValueError(f"{path}: expected one exclusive guest press")
    # logcat -v monotonic uses seconds with millisecond precision.
    start = round(float(presses[0].split()[0]) * 1000) * 1_000_000
    end = start + 55_000_000_000
    samples = [(round(float(line.split()[0]) * 1e9), line.split("mode=")[-1])
               for line in log if "sample ms=" in line]
    before = [mode for t, mode in samples if t < start]
    if not before or before[-1] != "640x480x16":
        raise ValueError(f"{path}: missing title")
    after = [(t, mode) for t, mode in samples if t >= start]
    if not after or after[0][0] > start + 1_500_000_000 or after[-1][0] < end:
        raise ValueError(f"{path}: incomplete intro log")
    for t, mode in after:
        if t < end and mode != "1280x1024x16":
            raise ValueError(f"{path}: unexpected intro mode {mode}")

    times = set()
    current = set()
    histories = []
    markers = []
    for line in (path / "raw").read_text().splitlines():
        if re.fullmatch(r"\d+\.\d+ \d+\.\d+", line):
            markers.append(round(float(line.split()[0]) * 1e9))
            if current:
                histories.append(current)
                current = set()
        elif re.fullmatch(r"\d+\s+\d+\s+\d+", line):
            stamp = int(line.split()[1])
            if 0 < stamp < 2**62:
                current.add(stamp)
                times.add(stamp)
    if current:
        histories.append(current)
    for left, right in zip(histories, histories[1:]):
        if left.isdisjoint(right) and max(left) < end and max(right) >= start:
            raise ValueError(f"{path}: non-overlapping layer histories")
    # The first two uptime readings bracket the injected tap to 10 ms precision.
    if len(markers) < 3 or not markers[0] <= start <= markers[1] + 50_000_000:
        raise ValueError(f"{path}: guest click and tablet clocks disagree")
    if not times or min(times) >= start or max(times) < end:
        raise ValueError(f"{path}: incomplete layer history")
    # Include the click and the transition, exclude all events at or beyond 55 s.
    return sum(start <= t < end for t in times) / 55


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("windows", type=Path, nargs="+")
    values = []
    for folder in parser.parse_args().windows:
        values.append(fps(folder))
        print(f"{folder.name} {values[-1]:.2f} FPS")
    print(f"Median {statistics.median(values):.2f} FPS")
