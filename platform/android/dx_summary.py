#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Summarize executing guest translations on the CPU, and separate COM traces."""
import argparse
from collections import Counter
import re
from pathlib import Path

from intro_summary import INTRO_SECONDS, window, measure, details

DX = ["DDRAW.DLL", "D3DIM.DLL", "D3DIM700.DLL", "D3D8.DLL", "D3D9.DLL"]


def summarize(path):
    start, end = window(path)
    fps, stats = measure(path)
    print(path.name, f"avg={fps:.2f} low={stats['low']:.2f}", details(path, INTRO_SECONDS, stats))
    totals, modules, calls = Counter(), Counter(), Counter()
    fields, hits, methods = Counter(), Counter(), Counter()
    previous = None
    clears = None
    loaded = set()
    for line in (path / "guest.log").read_text().splitlines():
        if previous is not None and float(line.split()[0]) * 1e9 < end:
            if "dximage " in line or "dxunload " in line:
                raise ValueError(f"{path}: module turnover during measurement")
            if "dxcache clears=" in line:
                current = int(line.split("=")[-1])
                if clears is not None and current != clears:
                    raise ValueError(f"{path}: FEX code cache recycled")
                clears = current
        if "dximage " in line:
            loaded.add(line.split()[-3].upper())
        if "dxhit " in line:
            name, n = line.split()[-2:]
            hits[name.upper()] += int(n)
        if "dxcom " in line:
            table = line.split("table=")[1].split()[0]
            for key, n in re.findall(r" (m\d+|rhw|xyz)=(\d+)", line):
                methods[table, key] += int(n)
        if any(tag in line for tag in ("dxpc ", "dxdp ", "work draws=", "reuse full_clears=")):
            fields.update({k: int(v) for k, v in re.findall(r"(\w+)=(\d+)", line)})
        if "sample ms=" not in line:
            continue
        stamp = round(float(line.split()[0]) * 1e9)
        if stamp >= end:
            break
        if start <= stamp:
            frame = int(re.search(r" frames=(\d+)", line)[1])
            if previous is not None:
                if not 0 < fields["samples"] < 4096 or not fields["blocks"] or \
                        sum(hits.values()) != fields["jit_pc"] or not fields["packets"]:
                    raise ValueError(f"{path}: missing or corrupt profile at {stamp}")
                totals.update(fields)
                modules.update(hits)
                calls.update(methods)
                totals["frames"] += frame - previous
            previous = frame
        fields.clear()
        hits.clear()
        methods.clear()

    frames = totals["frames"]
    cpu = totals["cpu_ns"] / frames / 1e6
    factor = cpu / totals["samples"]
    print(f"{frames} frames  worker={cpu:.3f} ms/f  samples={totals['samples']} "
          f"guest={factor*totals['jit_pc']:.3f} ms/f  "
          f"DX={factor*sum(modules[k] for k in DX):.3f} ms/f")
    print("loaded", sorted(loaded.intersection(DX + ["SRD3D.DLL", "SRDDRAW.DLL"])))
    for k, v in modules.most_common():
        print(f"{k} {v} {v*factor:.4f} ms/f")
    for k in ("draws", "indexed", "rhw", "primitives", "gates", "packets", "commands",
              "command_bytes", "vertex_bytes", "prefix_bytes", "copies", "growth",
              "user", "states", "same_states", "stages", "same_stages", "lights", "transforms"):
        print(k, round(totals[k]/frames, 3))
    for table in sorted({k for k, _ in calls}):
        print(table, " ".join(f"{key}={n/frames:.3f}" for (t, key), n in calls.items() if table == t))
    return totals, modules, calls


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("windows", type=Path, nargs="+")
    for folder in parser.parse_args().windows:
        summarize(folder)
