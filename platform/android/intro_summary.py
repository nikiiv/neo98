#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Measure S9 layer FPS and 1% lows from the Instant Action press."""
import argparse
import re
import statistics
from pathlib import Path

from combat_summary import pacing, texture_counts


INTRO_SECONDS = 47


def window(path, seconds=INTRO_SECONDS):
    log = (path / "guest.log").read_text().splitlines()
    # The desktop shortcut and earlier rounds share this process log.
    # Only the input after the device's pre-tap marker belongs to this run.
    with (path / "raw").open() as history:
        first = next(history, "").split()
    if len(first) != 2:
        raise ValueError(f"{path}: missing pre-tap marker")
    armed = float(first[0])
    presses = [line for line in log if "button=1 guest=" in line and float(line.split()[0]) >= armed]
    if len(presses) != 1 or "exclusive=1" not in presses[0]:
        raise ValueError(f"{path}: expected one exclusive guest press")
    # logcat -v monotonic uses seconds with millisecond precision.
    start = round(float(presses[0].split()[0]) * 1000) * 1_000_000
    end = start + seconds * 1_000_000_000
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

    return start, end


def presentations(path, start, end):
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
    # Include the click and the transition, exclude the endpoint.
    return sorted(t for t in times if start <= t < end)


def measure(path, seconds=INTRO_SECONDS):
    start, end = window(path, seconds)
    stamps = presentations(path, start, end)
    # Count events across the whole window. Use only internal gaps for lows.
    return len(stamps) / seconds, pacing(stamps)


def samples(path, duration):
    start, end = window(path, duration)
    log = (path / "guest.log").read_text()
    if "cpu=FEX" not in log or "gpu=Vulkan:" not in log:
        raise ValueError(f"{path}: missing backend evidence")
    # Guest counters have one-second granularity. Take complete intervals
    # only. The layer count above uses the entire window.
    rows = []
    for line in log.splitlines():
        if "sample ms=" in line:
            stamp = float(line.split()[0])
            if start <= stamp * 1e9 < end:
                rows.append((stamp, dict(re.findall(r"(\w+)=(\d+)", line))))
    if len(rows) < 2 or any(not 0 < b[0] - a[0] <= 1.2 for a, b in zip(rows, rows[1:])):
        raise ValueError(f"{path}: gap in guest counters")
    seconds = rows[-1][0] - rows[0][0]
    if seconds < duration - 3:
        raise ValueError(f"{path}: short guest observation")

    return rows, seconds


def overlay(path, duration):
    rows, _ = samples(path, duration)
    rates = []
    # Match AndroidFrames::PerSecond. The first interval overlaps the title.
    for _, values in rows[1:]:
        ms = int(values.get("ms", 0))
        if not ms or "displayed" not in values:
            raise ValueError(f"{path}: missing overlay sample")
        rates.append((1000 * int(values["displayed"]) + ms // 2) // ms)
    return (f"overlay min/median/max={min(rates)}/{statistics.median(rates):g}/{max(rates)} "
            f"below50={sum(rate < 50 for rate in rates)}/{len(rates)}")


def details(path, duration, stats):
    rows, seconds = samples(path, duration)

    def delta(key):
        return int(rows[-1][1][key]) - int(rows[0][1][key])

    frames = delta("frames")
    if frames == 0 and delta("draws") > 0:
        raise ValueError(f"{path}: Vulkan active but no guest DirectDraw presents (check child counters)")
    if frames <= 0 or delta("draws") <= 0:
        raise ValueError(f"{path}: inactive guest")
    # The on-screen FPS counts completed posts per interval. DX is
    # cumulative. The first interval starts before the measurement.
    posts = ""
    if all("displayed" in values for _, values in rows[1:]):
        count = sum(int(values["displayed"]) for _, values in rows[1:])
        posts = f"posts={count/seconds:.2f}/s "
    batching = ""
    if all("merged" in values for _, values in rows):
        batching = f"logical={(delta('draws') + delta('merged'))/frames:.1f}/frame "
    log = (path / "guest.log").read_text()
    if "textures read=" in log:
        trace = texture_counts(log, int(rows[0][1]["readbacks"]), int(rows[-1][1]["readbacks"]))
        for key in ("dual", "add", "different"):
            batching += f"{key}={trace[key]/frames:.2f}/frame "
        batching += f"dual_reads={trace['dual_reads']}/{delta('readbacks')} "
    return (f"{posts}guest={frames/seconds:.2f}/s over {seconds:.3f}s "
            f"draws={delta('draws')/frames:.1f}/frame {batching}reads={delta('readbacks')/frames:.3f}/frame "
            f"layer p95={stats['p95']:.2f}ms p99={stats['p99']:.2f}ms "
            f"over_budget={stats['over_budget']}/{stats['intervals']}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--seconds", type=int, choices=(INTRO_SECONDS, 55), default=INTRO_SECONDS,
                        help="Measure the first 47 s (55 reproduces EXP-011)")
    parser.add_argument("--details", action="store_true", help="Include guest counters and layer pacing")
    parser.add_argument("--overlay", action="store_true", help="Compare one-second FPS readings with layer timing")
    parser.add_argument("windows", type=Path, nargs="+")
    args = parser.parse_args()
    values, lows = [], []
    for folder in args.windows:
        average, stats = measure(folder, args.seconds)
        values.append(average)
        lows.append(stats["low"])
        print(f"{folder.name} {args.seconds}s avg={average:.2f} FPS 1% low={lows[-1]:.2f} FPS"
              + (" " + details(folder, args.seconds, stats) if args.details else "")
              + (" " + overlay(folder, args.seconds) if args.overlay else ""))
    print(f"Median avg={statistics.median(values):.2f} FPS 1% low={statistics.median(lows):.2f} FPS")
