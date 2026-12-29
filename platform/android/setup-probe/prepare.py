#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Prepare a private test APK's native dependencies. Run under build/android."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import hashlib
import io
import re
import subprocess
import tarfile
import urllib.request

SOURCE = Path(__file__).resolve().parent
REPO = "https://packages.termux.dev/apt/termux-main/"
PREFIX = Path("data/data/com.termux/files/usr")


def package(line):
    checksum, name, *files = line.split()
    archive = Path("debs") / (name.split("/")[-1].split("_")[0] + ".deb")
    if not archive.exists():
        with urllib.request.urlopen(REPO + name, timeout=90) as response:
            payload = response.read()
        if hashlib.sha256(payload).hexdigest() != checksum:
            raise RuntimeError(f"Unexpected download for {name}")
        archive.write_bytes(payload)
    if hashlib.sha256(archive.read_bytes()).hexdigest() != checksum:
        raise RuntimeError(f"Wrong version of {archive}. Use the matching archive or a fresh cache.")
    data = subprocess.check_output(["tar", "-xOf", archive, "data.tar.xz"])
    with tarfile.open(fileobj=io.BytesIO(data), mode="r:xz") as tar:
        for entry in files:
            filename, relative = entry.split("=")
            member = tar.getmember("./" + str(PREFIX / relative))
            if not member.isfile():
                raise RuntimeError(f"Expected a regular file for {entry}")
            if filename.endswith(".bin"):
                dest = Path("probe/assets") / filename
            else:
                dest = Path("probe/lib/arm64-v8a") / filename
            dest.write_bytes(tar.extractfile(member).read())


def prepare(extra=()):
    import os
    sdk = Path(os.environ.get("ANDROID_HOME", "sdk-local"))
    if not sdk.is_dir():
        raise SystemExit("Set ANDROID_HOME to the SDK root")
    Path("debs").mkdir(exist_ok=True)
    lib = Path("probe/lib/arm64-v8a")
    lib.mkdir(parents=True, exist_ok=True)
    assets = Path("probe/assets")
    assets.mkdir(parents=True, exist_ok=True)
    entries = (SOURCE / "probe-packages.txt").read_text().splitlines()
    for executable in ('libmtools.so', 'libcabextract.so'):
        (lib / executable).unlink(missing_ok=True)
    entries.extend(extra)
    with ThreadPoolExecutor(4) as pool:
        list(pool.map(package, entries))
    # Android extracts only lib*.so. Map each versioned ELF dependency to
    # a signed APK library using the original filename at load time.
    names = {pair.split("=")[0] for line in entries for pair in line.split()[2:]}
    actual = {file.name for file in lib.iterdir()}
    if actual != {name for name in names if name.endswith(".so")}:
        raise RuntimeError("Unexpected files in the probe library directory")
    tools = next((sdk / "ndk").glob("29.*/toolchains/llvm/prebuilt/*/bin"))
    aliases = {}
    for binary in sorted(lib.glob("*.so")):
        dynamic = subprocess.check_output([tools / "llvm-readelf", "-d", binary], text=True)
        for needed in re.findall(r"NEEDED.*?\[([^\]]+)\]", dynamic):
            if needed + ".so" in names:
                aliases[needed] = needed + ".so"
    (assets / "libs.txt").write_text("".join(f"{key} {aliases[key]}\n" for key in sorted(aliases)))
    print(f"Prepared {len(actual)} ARM64 binaries")
    return tools, assets


def main():
    tools, assets = prepare()
    subprocess.run([tools / "clang", "-target", "i386-unknown-none", "-c",
                    SOURCE / "boot.S", "-o", "probe/boot.o"], check=True)
    subprocess.run([tools / "llvm-objcopy", "-O", "binary", "--only-section=.text",
                    "probe/boot.o", assets / "boot.bin"], check=True)
    disk = (assets / "boot.bin").read_bytes()
    if len(disk) != 512 or disk[-2:] != b"\x55\xaa":
        raise RuntimeError("Bad boot sector")
    print("Boot sector ready")


if __name__ == "__main__":
    main()
