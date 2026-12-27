#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Summarize one marked flight interval from a single --measure PID log."""
import argparse
import datetime
import math
from pathlib import Path
import re


def seconds(clock):
    stamp = datetime.time.fromisoformat(clock)
    return 3600 * stamp.hour + 60 * stamp.minute + stamp.second + stamp.microsecond / 1e6


def report(path, start, duration):
    log = path.read_text()
    if 'cpu=FEX' not in log or 'gpu=Vulkan:' not in log:
        raise ValueError('Missing FEX or Vulkan startup evidence')
    samples = []
    for line in log.splitlines():
        if 'sample ms=' not in line:
            continue
        elapsed = (seconds(line.split()[1]) - start) % 86400
        if elapsed < duration:
            samples.append({k: int(v) for k, v in re.findall(r'(\w+)=(\d+)', line)})
    if len(samples) < 2:
        raise ValueError('No complete samples in the selected flight window')
    times = sum(row['ms'] for row in samples)
    if abs(times / 1000 - duration) > 2:
        raise ValueError(f'Incomplete sample coverage, found {times} ms of {duration} s')
    rates = [row['displayed'] * 1000 / row['ms'] for row in samples]
    print(f'{len(samples)} samples, {times} ms covered')
    print(f'Window posts/s {sum(row["displayed"] for row in samples) * 1000 / times:.2f} '
          f'(range {min(rates):.2f} to {max(rates):.2f})')
    for key in ('frames', 'draws', 'submits', 'readbacks', 'jit'):
        print(f'{key} {samples[0][key]} to {samples[-1][key]}')
    if samples[-1]['jit'] <= samples[0]['jit'] or samples[-1]['draws'] <= samples[0]['draws']:
        raise ValueError('Missing translation or draw activity')
    print('Windows with zero display posts', sum(rate == 0 for rate in rates))


def present_times(path):
    # The second column from SurfaceFlinger --latency is actualPresentTime.
    # Accept a deduplicated timestamp list or concatenated raw dumps.
    stamps = set()
    rows = [line.split() for line in path.read_text().splitlines() if line.strip()]
    raw = any(len(row) == 3 for row in rows)
    for fields in rows:
        # Raw dumps repeat a one-column refresh period before each batch.
        if raw and len(fields) == 1:
            continue
        if len(fields) not in (1, 3):
            raise ValueError('Expected a display timestamp or Android latency row')
        ns = int(fields[len(fields) // 2])
        if 0 < ns < 2**62:
            stamps.add(ns)
    times = sorted(stamps)
    gaps = sorted((b - a) / 1e6 for a, b in zip(times, times[1:]))
    if not gaps:
        raise ValueError('Need at least two actual present timestamps')
    print(f'{len(gaps)} display intervals over {sum(gaps) / 1000:.2f} s')
    for percentile in (50, 95, 99, 100):
        print(f'p{percentile} {gaps[math.ceil(percentile * len(gaps) / 100) - 1]:.3f} ms')
    print('Intervals over 100 ms', sum(delta > 100 for delta in gaps))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log', type=Path)
    parser.add_argument('start', type=seconds, help='First controllable flight in the log clock, HH:MM:SS')
    parser.add_argument('--seconds', default=300, type=int)
    parser.add_argument('--presents', type=Path, help='Optional independent presentation capture')
    args = parser.parse_args()
    if args.seconds <= 0:
        parser.error('Use a positive interval')
    report(args.log, args.start, args.seconds)
    if args.presents:
        present_times(args.presents)


if __name__ == '__main__':
    main()
