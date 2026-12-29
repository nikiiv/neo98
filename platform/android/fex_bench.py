#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Compare FEX block limits in fresh processes without Windows or Vulkan."""
import argparse
from pathlib import Path
import re
from renderer_bench import build
from smoke import OUT, PACKAGE, adb


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library", type=Path, help="AGP state probe obj/arm64-v8a/libneo98.so")
    parser.add_argument("label", help="Unused output directory under build/android/perf")
    parser.add_argument("--limit", type=int, default=64)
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
    try:
        adb("push", str(args.library), remote + "/libneo98.so")
        adb("push", str(bench), remote + "/fexbench")
        adb("shell", "chmod", "700", remote + "/fexbench")
        for trial in range(3):
            limits = (300, args.limit)
            for limit in reversed(limits) if trial % 2 else limits:
                result = adb("shell", f"cd {remote} && LD_LIBRARY_PATH=. NEO98_FEX_MAXINST={limit} ./fexbench")
                (folder / f"{limit}-{trial}.txt").write_bytes(result)
                lines = result.decode().splitlines()
                if len(lines) != 14:
                    raise ValueError("Incomplete benchmark")
                for line in lines:
                    values = dict(item.split("=") for item in line.split())
                    warm = values["phase"] == "warm"
                    if (int(values["translations"]) == 0) != warm or (int(values["compile_ns"]) == 0) != warm:
                        raise ValueError("Unexpected cold, warm or invalidated translation count")
                print(f"PASS trial={trial} maxinst={limit}")
    finally:
        adb("shell", "rm", "-f", remote + "/fexbench", remote + "/libneo98.so")
        adb("shell", "rmdir", remote)


if __name__ == "__main__":
    main()
