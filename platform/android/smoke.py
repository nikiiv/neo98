#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Exercise the native window lifecycle on an explicitly selected debug device."""
import os
from pathlib import Path
import subprocess
import time


OUT = Path(__file__).resolve().parents[2] / "build/android"
PACKAGE = "org.neo98.android"


def adb(*args):
    return subprocess.check_output(["adb", "-s", os.environ["ANDROID_SERIAL"], *args], timeout=60)


def start():
    print(adb("shell", "am", "start", "-W", "-n", PACKAGE + "/android.app.NativeActivity").decode())
    return adb("shell", "pidof", PACKAGE).decode().strip()


def wait_for(pid, events):
    deadline = time.monotonic() + 15
    while time.monotonic() < deadline:
        log = adb("logcat", "-d", "--pid=" + pid, "-s", "Neo98:I").decode()
        (OUT / "lifecycle.log").write_text(log)
        if " E Neo98" in log:
            raise RuntimeError(log)
        remaining = log
        for event in events:
            if event not in remaining:
                break
            remaining = remaining.split(event, 1)[1]
        else:
            return
        time.sleep(0.25)
    raise RuntimeError(f"Missing {event} in {log}")


def capture(name):
    from PIL import Image
    path = OUT / name
    path.write_bytes(adb("exec-out", "screencap", "-p"))
    with Image.open(path) as frame:
        rgb = frame.convert("RGB")
        actual = [rgb.getpixel((frame.width * x // 4, frame.height // 2)) for x in (1, 3)]
        if actual != [(16, 80, 128), (48, 192, 96)]:
            raise RuntimeError(f"{name} has unexpected colors {actual}")


def main():
    if adb("shell", "getprop", "sys.boot_completed").strip() != b"1":
        raise RuntimeError("Wait for boot completion")
    apk, = (OUT / "app/outputs/apk/debug").glob("*.apk")
    if subprocess.run(["adb", "-s", os.environ["ANDROID_SERIAL"], "shell", "run-as", PACKAGE,
                       "test", "-f", "files/launch"], capture_output=True).returncode == 0:
        raise RuntimeError("Clear the guest selector before replacing the running debug application")
    print(adb("install", "-r", str(apk)).decode())
    adb("shell", "am", "force-stop", PACKAGE)
    pid = start()
    frame = ["mismatches=0 ", "Vulkan probe PASS", "post=0"]
    events = ["FEX block=01000010", "FEX block=0100000b", "eax=42 translations=",
              "FEX block=01000010", "FEX block=0100000a", "eax=7 translations=",
              "FEX aliases PASS", "FEX CPUID brand=", "cores=1 apic=0",
              "FEX probe PASS", "native arm64 page=", "resume"] + frame
    wait_for(pid, events)
    time.sleep(1)
    capture("first.png")
    adb("shell", "input", "keyevent", "HOME")
    events.extend(["pause", "surface destroyed"])
    wait_for(pid, events)
    if start() != pid:
        raise RuntimeError("Process changed during resume")
    wait_for(pid, events + ["resume"] + frame)
    time.sleep(1)
    capture("second.png")
    print(f"PASS native frames before and after Home in PID {pid}")


if __name__ == "__main__":
    main()
