#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Compare FEX block limits or two runtime builds without Windows or Vulkan."""
import argparse
from pathlib import Path
import re
from renderer_bench import build
from smoke import OUT, PACKAGE, adb


def check(result, mode):
    rows = [dict(item.split("=") for item in line.split()) for line in result.decode().splitlines()]
    prime = ["prime"] * 3 if mode == "budget" else []
    phases = ["single"] if mode == "single" else ["cold", *prime, *(["warm"] * 5), "invalidate"]
    if [(row["case"], row["phase"]) for row in rows] != [
            (case, phase) for case in ("inline", "calls") for phase in phases]:
        raise ValueError("Incomplete benchmark")
    for row in rows:
        warm = row["phase"] == "warm"
        if row["phase"] != "prime" and ((int(row["translations"]) == 0) != warm or
                                       (int(row["compile_ns"]) == 0) != warm):
            raise ValueError("Unexpected cold, warm or invalidated translation count")
        if bool(int(row["exits"])) != bool(mode):
            raise ValueError("Unexpected block budget exits")
    return [(v["result"], v["exits"], v["trace"]) for v in rows]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library", type=Path, help="AGP state probe obj/arm64-v8a/libneo98.so")
    parser.add_argument("label", help="Unused output directory under build/android/perf")
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--limit", type=int, default=64)
    group.add_argument("--against", type=Path, help="Second libneo98.so at the same 300 instruction cap")
    args = parser.parse_args()
    if not 32 <= args.limit <= 600 or args.limit == 300:
        parser.error("Choose a candidate between 32 and 600 different from the 300 control")
    if adb("shell", "pidof " + PACKAGE + " || true").strip():
        parser.error("Exit the guest before measuring FEX")
    folder = OUT / "perf" / args.label
    folder.mkdir(parents=True, exist_ok=False)
    bench = folder / "fexbench"
    build(args.library, bench, Path(__file__).with_suffix(".cpp"))
    remote = adb("shell", "mktemp -d /data/local/tmp/neo98-fex.XXXXXXXX").decode().strip()
    if not re.fullmatch(r"/data/local/tmp/neo98-fex\.[A-Za-z0-9]+", remote):
        raise ValueError("Unexpected device scratch location")
    builds = {"A": args.library, "B": args.against} if args.against else {"A": args.library}
    created = []
    try:
        for key, library in builds.items():
            adb("shell", "mkdir", remote + "/" + key)
            created.append(key)
            adb("push", str(library), remote + "/" + key + "/libneo98.so")
        adb("push", str(bench), remote + "/fexbench")
        adb("shell", "chmod", "700", remote + "/fexbench")
        pair = [("A", 300), ("B", 300) if args.against else ("A", args.limit)]
        if args.against:
            for key in builds:
                # Exercise a far conditional exit and verify fault recovery separately.
                output = adb("shell", f"cd {remote} && LD_LIBRARY_PATH=./{key} NEO98_FEX_MAXINST=4000 ./fexbench long")
                (folder / f"{key}-long.txt").write_bytes(output)
        reference = {}
        for trial in range(6 if args.against else 3):
            for key, limit in reversed(pair) if trial % 2 else pair:
                modes = ["", "budget", "single"] if args.against else [""]
                for mode in modes:
                    result = adb("shell", f"cd {remote} && LD_LIBRARY_PATH=./{key} NEO98_FEX_MAXINST={limit} ./fexbench {mode}")
                    label = f"{key}-{mode or 'free'}" if args.against else str(limit)
                    (folder / f"{label}-{trial}.txt").write_bytes(result)
                    trace = check(result, mode)
                    if reference.setdefault(mode, trace) != trace:
                        raise ValueError("Result or budget resume sequence changed")
                print(f"PASS trial={trial} build={key} maxinst={limit}")
    finally:
        for key in created:
            adb("shell", "rm", "-f", remote + "/" + key + "/libneo98.so")
            adb("shell", "rmdir", remote + "/" + key)
        adb("shell", "rm", "-f", remote + "/fexbench")
        adb("shell", "rmdir", remote)


if __name__ == "__main__":
    main()
