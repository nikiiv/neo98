#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Build a Vulkan control workload against the exact built Android shared object."""
import argparse
import json
import os
import re
from pathlib import Path
import shlex
import subprocess

from smoke import PACKAGE, OUT, adb


def build(library, binary, source=Path(__file__).with_suffix(".cpp")):
    # Use the same target API, compiler and sysroot as the selected AGP variant.
    database = OUT / "native" / library.parents[3].name / library.parents[2].name / "arm64-v8a"
    entries = json.loads((database / "compile_commands.json").read_text())
    row = next(item for item in entries if item["file"].endswith("/host_vulkan.cpp"))
    args = shlex.split(row["command"])
    flags = [x for x in args if x.startswith(("--target=", "--sysroot="))]
    if len(flags) != 2:
        raise ValueError("Check the NDK compile database")
    subprocess.run([args[0], *flags, "-std=c++20", "-O2", "-static-libstdc++", "-Wall", "-Wextra", "-Werror",
                    source, library, "-llog", "-o", binary], check=True)


def pipeline_trial(remote, output):
    # A new directory starts empty. Each pair gets the same working set in
    # two different processes. Discard its file before the next pair.
    try:
        prior = None
        for phase in ("cold", "warm"):
            log = adb("shell", f"cd {remote} && LD_LIBRARY_PATH=. ./renderbench pipeline driver.bin")
            (output / (phase + ".txt")).write_bytes(log)
            text = log.decode()
            image = re.search(r"pixels=(\d+) checksum=([0-9a-f]+) commands=(\d+)", text)
            stats = re.search(r"^loaded=(.+)$", text, re.M)
            if not image or not stats:
                raise ValueError("Missing pipeline trial data")
            data = dict(item.split("=") for item in stats[0].split())
            if phase == "cold":
                if int(data["loaded"]) or not int(data["saved"]) or not int(data["created"]):
                    raise ValueError("Expected creation and a save from an empty cache")
                prior = image.groups(), data
            elif (image.groups() != prior[0] or data["created"] != prior[1]["created"] or
                  data["loaded"] != prior[1]["saved"]):
                raise ValueError("Pipeline workload, image or cache size changed")
            print(phase, stats[0])
    finally:
        adb("shell", "rm", "-f", remote + "/driver.bin")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library", type=Path, help="AGP intermediates/cxx/.../obj/arm64-v8a/libneo98.so")
    parser.add_argument("label", help="Unused output directory")
    parser.add_argument("--against", type=Path, help="Second AGP library for alternating paired trials")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--pipeline", action="store_true", help="Cold and warm pipeline creation in separate processes")
    mode.add_argument("--coverage", action="store_true", help="Isolate coverage, overlap and blending at 1280x1024")
    mode.add_argument("--fan-sets", action="store_true", help="Interleave additive and dual-stage fans with one or two maps")
    mode.add_argument("--flyby", action="store_true", help="Isolate blend pipeline and texture switching at 1280x1024")
    mode.add_argument("--particles", action="store_true", help="Sweep additive strip groups at 1280x1024")
    mode.add_argument("--dense", action="store_true", help="Sweep point and triangle fan pressure through 2000 calls")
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
    cases = [(args.library, folder)] if not args.against else [
        (args.library, folder / "control"), (args.against, folder / "candidate")]
    for library, path in cases:
        path.mkdir(exist_ok=True)
        build(library, path / "renderbench")
    remote = adb("shell", "mktemp -d /data/local/tmp/neo98-bench.XXXXXXXX").decode().strip()
    if not remote.startswith("/data/local/tmp/neo98-bench.") or not remote.rsplit(".", 1)[1].isalnum():
        raise ValueError("Unexpected device scratch location")
    job = "renderbench"
    if args.coverage:
        job += " coverage {trial}"
    elif args.fan_sets:
        job += " fan-sets {trial}"
    elif args.flyby:
        job += " flyby {trial}"
    elif args.particles:
        job += " particles"
    elif args.dense:
        job += " dense"
    elif args.prefix:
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
        for i in range(3):
            for library, path in (cases if i % 2 == 0 else reversed(cases)):
                if adb("shell", "pidof " + PACKAGE + " || true").strip():
                    raise RuntimeError("Guest started during the sweep")
                adb("push", str(library), remote + "/libneo98.so")
                adb("push", str(path / "renderbench"), remote + "/renderbench")
                adb("shell", "chmod", "700", remote + "/renderbench")
                if args.pipeline:
                    output = path / f"trial{i}"
                    output.mkdir()
                    pipeline_trial(remote, output)
                    continue
                with (path / f"trial{i}.txt").open("xb") as stream:
                    stream.write(adb("shell", "dumpsys thermalservice | grep 'Thermal Status' || true"))
                    stream.flush()
                    subprocess.run(["adb", "-s", os.environ["ANDROID_SERIAL"], "shell",
                                    "cd " + remote + " && LD_LIBRARY_PATH=. ./" + job.format(trial=i)],
                                   stdout=stream, stderr=subprocess.STDOUT, timeout=300, check=True)
    finally:
        adb("shell", "rm", "-f", remote + "/renderbench", remote + "/libneo98.so")
        adb("shell", "rmdir", remote)


if __name__ == "__main__":
    main()
