#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Capture one marked Instant Action round from an already focused debug guest."""
import argparse
import os
import re
import subprocess
import time

from smoke import PACKAGE, OUT, adb


def shell(command):
    return adb("shell", command).decode().strip()


def capture(folder, start):
    pid = shell("pidof " + PACKAGE)
    if not pid.isdecimal():
        raise ValueError("Expected one guest process")

    def check():
        if (PACKAGE + "/" + PACKAGE + ".MachineActivity" not in shell("dumpsys window | grep mCurrentFocus")
                or shell("pidof " + PACKAGE) != pid):
            raise RuntimeError("Machine lost focus or changed PID")

    def wait(t):
        time.sleep(max(0, start + t - time.monotonic()))

    def shot(name):
        check()
        (folder / name).write_bytes(adb("exec-out", "screencap", "-p"))

    check()
    layers = shell("dumpsys SurfaceFlinger --list | grep " + PACKAGE)
    layer = re.search(r"\{(" + re.escape(PACKAGE) + r"/[\w.]+MachineActivity\$_" + pid + r"#\d+)", layers)
    if not layer:
        raise ValueError("No matching activity buffer layer")
    folder.mkdir(parents=True, exist_ok=False)
    wait(68)
    shot("pre.png")
    wait(73)
    command = f"""for i in $(seq 1 47); do
        cat /proc/uptime
        dumpsys SurfaceFlinger --latency '{layer[1]}'
        cat /sys/class/kgsl/kgsl-3d0/gpubusy
        cat /sys/devices/system/cpu/cpu*/cpufreq/scaling_cur_freq
        run-as {PACKAGE} sh -c 'cat /proc/{pid}/task/*/stat; grep VmRSS /proc/{pid}/status'
        sleep .67
    done"""
    with (folder / "raw").open("wb") as stream, (folder / "input.log").open("w") as inputs:
        with subprocess.Popen(["adb", "-s", os.environ["ANDROID_SERIAL"], "shell", command],
                              stdout=stream) as reader:
            for i in range(30):
                wait(75 + i)
                key = ("LEFT", "DOWN", "RIGHT", "UP", None)[i % 5]
                if key:
                    check()
                    elapsed = time.monotonic() - start
                    print(f"{elapsed:.3f} SPACE DPAD_{key}", file=inputs, flush=True)
                    if elapsed > 75.5 + i:
                        raise ValueError("Late input")
                    shell("input keycombination -t 460 SPACE DPAD_" + key)
            if reader.wait(timeout=30):
                raise ValueError("Telemetry shell failed")
    shot("end.png")
    (folder / "guest.log").write_bytes(adb("logcat", "-v", "monotonic", "-d", "--pid=" + pid, "-s", "Neo98:I"))
    state = shell("dumpsys thermalservice | grep 'Thermal Status'") + "\n"
    state += shell("dumpsys battery | grep '^  temperature:'")
    (folder / "state").write_text(state + "\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("label", help="Unused output name under build/android/perf")
    parser.add_argument("--elapsed", type=float, default=0, help="Seconds since mission selection")
    args = parser.parse_args()
    if not re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_.-]*", args.label) or not 0 <= args.elapsed <= 65:
        parser.error("Use a simple label and 0–65 seconds since selection")
    capture(OUT / "perf" / args.label, time.monotonic() - args.elapsed)
