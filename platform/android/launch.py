#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Choose the debug activity's guest or native probes on a dedicated AVD."""
import argparse
import os
import subprocess
from smoke import PACKAGE, adb


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("target", help=r"desktop, probes, or a guest path such as C:\WINDOWS\NOTEPAD.EXE")
    parser.add_argument("--args", default="", help="Guest command line after the executable")
    parser.add_argument("--guest-hz", type=int, default=60, choices=range(60, 241), metavar="60..240")
    parser.add_argument("--measure", action="store_true", help="Log render counters and guest debug strings locally")
    parser.add_argument("--fps", action="store_true", help="Show window and DirectDraw rates on screen")
    parser.add_argument("--desktop", default="", metavar="WIDTHxHEIGHT",
                        help="Set the guest Windows desktop size for this session")
    args = parser.parse_args()
    target = args.target
    if args.fps and target == 'probes':
        parser.error("Choose a guest program or desktop for the FPS counter")
    if args.desktop:
        width, _, height = args.desktop.partition('x')
        if (target == 'probes' or not width.isdecimal() or not height.isdecimal() or
                not 320 <= int(width) <= 4096 or not 200 <= int(height) <= 4096):
            parser.error("Choose a guest desktop between 320x200 and 4096x4096")
    if len(args.args.encode()) > 1024 or any(ord(char) < 32 for char in args.args):
        parser.error("Use a single line of up to 1024 bytes for guest arguments")
    if target in ('desktop', 'probes') and args.args:
        parser.error("Arguments require a direct executable")
    if target not in ('desktop', 'probes'):
        if (not target.startswith('C:\\') or '..' in target.split('\\') or
                len(target.encode()) >= 260 or any(ord(char) < 32 for char in target)):
            parser.error("Use a full guest path on drive C")
    device = ["adb", "-s", os.environ["ANDROID_SERIAL"]]
    private = [*device, "shell", "-T", "run-as", PACKAGE]
    if adb('shell', 'getprop', 'ro.kernel.qemu').strip() != b'1':
        raise RuntimeError("Choose the dedicated emulator")
    if subprocess.run(device + ['shell', 'pidof', PACKAGE], stdout=subprocess.DEVNULL).returncode == 0:
        raise SystemExit("The app process is still running. Exit the guest before changing modes.")
    if target == 'probes':
        subprocess.run(private + ['rm', '-f', 'files/launch'], check=True)
    else:
        location = subprocess.run(private + ['cat', 'files/machine.path'], capture_output=True)
        if location.returncode == 0:
            home = '/storage/emulated/0/Documents/Neo98'
            if location.stdout.decode().strip() != home:
                raise SystemExit("Check the installation folder in Windows setup.")
            probe = [*device, 'shell']
        else:
            home = 'files/machine'
            probe = private
        for path in (home + '/C', home + '/C.registry'):
            if subprocess.run(probe + ['test', '-e', path]).returncode:
                raise SystemExit("Missing drive or journal. Complete the import in Windows setup.")
        trace = "measure" if args.measure else ""
        overlay = "fps" if args.fps else ""
        selector = '\n'.join((target, args.args, str(args.guest_hz), trace, args.desktop, overlay)).encode()
        subprocess.run(private + ['tee', 'files/launch.tmp'], input=selector,
                       stdout=subprocess.DEVNULL, check=True)
        subprocess.run(private + ['mv', 'files/launch.tmp', 'files/launch'], check=True)
    print(adb('shell', 'am', 'start', '-W', '-n', PACKAGE + '/android.app.NativeActivity').decode())


if __name__ == '__main__':
    main()
