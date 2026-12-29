#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Build a Vulkan control workload against the exact built Android shared object."""
import argparse
import json
import os
from pathlib import Path
import shlex
import subprocess

from smoke import PACKAGE, OUT, adb


def build(library, binary):
    # Use the same target API, compiler and sysroot as the selected AGP variant.
    database = OUT / "native" / library.parents[3].name / library.parents[2].name / "arm64-v8a"
    entries = json.loads((database / "compile_commands.json").read_text())
    row = next(item for item in entries if item["file"].endswith("/host_vulkan.cpp"))
    args = shlex.split(row["command"])
    flags = [x for x in args if x.startswith(("--target=", "--sysroot="))]
    if len(flags) != 2:
        raise ValueError("Check the NDK compile database")
    subprocess.run([args[0], *flags, "-std=c++20", "-O2", "-static-libstdc++", "-Wall", "-Wextra", "-Werror",
                    Path(__file__).with_suffix(".cpp"), library, "-llog", "-o", binary], check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library", type=Path, help="AGP intermediates/cxx/.../obj/arm64-v8a/libneo98.so")
    parser.add_argument("label", help="Unused output directory")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--mixed", action="store_true", help="Use the measured tiny primitive and blend mix")
    mode.add_argument("--writable", action="store_true", help="Use mixed draws with writable color synchronization")
    mode.add_argument("--clear", action="store_true", help="Use the writable workload with a full-clear hint")
    mode.add_argument("--prefix", action="store_true", help="Copy the vertex prefix for each mixed draw")
    mode.add_argument("--compact", action="store_true", help="Copy only each mixed draw's vertex span")
    parser.add_argument("--1280", action="store_true", dest="target_only", help="Only run 1280x1024")
    args = parser.parse_args()
    if Path(args.label).name != args.label or args.label in {"", ".", ".."}:
        parser.error("Use a simple label")
    if adb("shell", "getprop", "ro.product.cpu.abi").strip() != b"arm64-v8a":
        parser.error("Choose an ARM64 Android device")
    if adb("shell", "pidof " + PACKAGE + " || true").strip():
        parser.error("Exit the guest before submitting offscreen work")
    folder = OUT / "perf" / args.label
    folder.mkdir(parents=True, exist_ok=False)
    exe = folder / "renderbench"
    build(args.library, exe)
    remote = adb("shell", "mktemp -d /data/local/tmp/neo98-bench.XXXXXXXX").decode().strip()
    if not remote.startswith("/data/local/tmp/neo98-bench.") or not remote.rsplit(".", 1)[1].isalnum():
        raise ValueError("Unexpected device scratch location")
    job = "renderbench"
    if args.prefix:
        job += " prefix"
    elif args.compact:
        job += " compact"
    elif args.clear:
        job += " clear"
    elif args.writable:
        job += " writable"
    elif args.mixed:
        job += " mixed"
    if args.target_only:
        job += " --1280"
    try:
        adb("push", str(args.library), remote + "/libneo98.so")
        adb("push", str(exe), remote + "/renderbench")
        adb("shell", "chmod", "700", remote + "/renderbench")
        for i in range(3):
            with (folder / f"trial{i}.txt").open("xb") as stream:
                subprocess.run(["adb", "-s", os.environ["ANDROID_SERIAL"], "shell",
                                "cd " + remote + " && LD_LIBRARY_PATH=. ./" + job],
                               stdout=stream, stderr=subprocess.STDOUT, timeout=300, check=True)
    finally:
        adb("shell", "rm", "-f", remote + "/renderbench", remote + "/libneo98.so")
        adb("shell", "rmdir", remote)


if __name__ == "__main__":
    main()
