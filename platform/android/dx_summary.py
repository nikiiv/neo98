#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Summarize executing guest translations on the CPU, and separate COM traces."""
import argparse
from collections import Counter
import re
import sys
from pathlib import Path

from intro_summary import INTRO_SECONDS, window, measure, details

DX = ["DDRAW.DLL", "D3DIM.DLL", "D3DIM700.DLL", "D3D8.DLL", "D3D9.DLL"]


def device_report(table, calls, frames):
    # A Surface7 Lock and a Device7 DrawPrimitive occupy the same slot.
    # Require the caller to identify the device vtable from the trace.
    sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
    try:
        from arm64_dx import DX as sdk, parse_interfaces
    finally:
        sys.path.pop(0)
    device = next(row for row in parse_interfaces(sdk / "d3d.itf") if row[1] == "IDirect3DDevice7")
    names = ["QueryInterface", "AddRef", "Release"] + [row[1] for row in device[3]]
    named = {name: calls[table, f"m{i}"] for i, name in enumerate(names)}
    if not named["BeginScene"] or not named["EndScene"] or not any(
            n for name, n in named.items() if name.startswith("Draw")):
        raise ValueError(f"{table}: no matching device scene and draw calls")
    print(f"IDirect3DDevice7 {table} methods/frame={sum(named.values()) / frames:.3f}")
    for name, n in named.items():
        if n:
            print(f"{name} {n} {n / frames:.3f}/frame")
    return named


def summarize(path, device=None):
    start, end = window(path)
    fps, stats = measure(path)
    print(path.name, f"avg={fps:.2f} low={stats['low']:.2f}", details(path, INTRO_SECONDS, stats))
    totals, modules, calls = Counter(), Counter(), Counter()
    fields, hits, methods = Counter(), Counter(), Counter()
    previous = None
    clears = None
    loaded = set()
    for line in (path / "guest.log").read_text().splitlines():
        if not line.strip() or line.startswith("---------"):
            continue
        if previous is not None and float(line.split()[0]) * 1e9 < end:
            if "dximage " in line or "dxunload " in line:
                raise ValueError(f"{path}: module turnover during measurement")
            if "dxcache clears=" in line:
                current = int(line.split("=")[-1])
                if clears is not None and current != clears:
                    raise ValueError(f"{path}: FEX code cache recycled")
                clears = current
        if "dxguid " in line and " iid=" in line:
            iid = line.split(" iid=")[1].strip()
            if iid in ("IDirect3D7", "HAL", "TnLHAL", "RGB"):
                print(line.split("dxguid ")[1])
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
                if (frame <= previous or not fields["cpu_ns"] or not fields["blocks"] or
                        not 0 < fields["jit_pc"] <= fields["samples"] < 4096 or
                        sum(hits.values()) != fields["jit_pc"] or not fields["packets"]):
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
    if device:
        device_report(device, calls, frames)
    return totals, modules, calls


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("windows", type=Path, nargs="+")
    parser.add_argument("--device7", help="Decode an identified IDirect3DDevice7 table using sdk/dx/d3d.itf")
    args = parser.parse_args()
    if args.device7 and len(args.windows) != 1:
        parser.error("Table addresses belong to a single process")
    for folder in args.windows:
        summarize(folder, args.device7)
