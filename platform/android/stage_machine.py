#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Stream a closed drive and journal into a fresh private debug installation."""
import fcntl
import hashlib
import os
from pathlib import Path
import subprocess
import tarfile
import tempfile

from smoke import OUT, PACKAGE


def snapshot(folder, archive):
    drive = folder / 'C'
    journal = folder / 'C.registry'
    if drive.is_symlink() or journal.is_symlink() or not drive.is_dir() or not journal.is_file():
        raise RuntimeError("Expected C and C.registry in the machine folder")
    with (folder / 'C.host-lock').open('rb') as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            raise SystemExit("Source machine busy. Close it before staging.")
        entries = [drive, *sorted(drive.rglob('*')), journal]
        digest = hashlib.sha256()
        with tarfile.open(fileobj=archive, mode='w|', format=tarfile.GNU_FORMAT, dereference=True) as tar:
            for path in entries:
                if path.is_symlink() or not (path.is_dir() or path.is_file()):
                    raise RuntimeError(f"Unexpected special file in machine at {path.relative_to(folder)}")
                if path.name.endswith(('.host-lock', '.host-open')):
                    continue
                name = str(path.relative_to(folder))
                info = tar.gettarinfo(str(path), arcname=name)
                info.uid = info.gid = 0
                info.uname = info.gname = ''
                info.mode = 0o700 if path.is_dir() else 0o600
                if path.is_dir():
                    tar.addfile(info)
                else:
                    with path.open('rb') as stream:
                        tar.addfile(info, stream)
                    digest.update(name.encode())
                    digest.update(info.size.to_bytes(8, 'little'))
        return digest.hexdigest(), hashlib.sha256(journal.read_bytes()).hexdigest()


def main():
    serial = os.environ['ANDROID_SERIAL']
    adb = ['adb', '-s', serial]
    if subprocess.check_output(adb + ['shell', 'getprop', 'ro.kernel.qemu']).strip() != b'1':
        raise RuntimeError('Select the dedicated emulator')
    if subprocess.check_output(adb + ['emu', 'avd', 'name']).splitlines()[0] != b'Neo98_API36_ARM64':
        raise RuntimeError('Unexpected AVD')
    if subprocess.run(adb + ['shell', 'pidof', PACKAGE], stdout=subprocess.DEVNULL).returncode == 0:
        raise SystemExit('Stop the debug activity before staging')
    OUT.mkdir(parents=True, exist_ok=True)
    run = [*adb, 'shell', '-T', 'run-as', PACKAGE]
    subprocess.run(run + ['mkdir', '-p', 'files'], check=True)
    subprocess.run(run + ['test', '!', '-e', 'files/machine'], check=True)
    with tempfile.TemporaryFile(dir=OUT) as archive:
        manifest, journal = snapshot(Path.home() / 'Neo98', archive)
        print(f"Snapshot {archive.tell()} bytes, path/size digest {manifest}, journal SHA256 {journal}", flush=True)
        archive.seek(0)
        upload(run, archive, journal)


def upload(run, archive, journal):
    private = subprocess.check_output(run + ['mktemp', '-d', 'files/import.XXXXXXXX']).decode().strip()
    subprocess.run(run + ['tar', '-xf', '-', '-C', private], stdin=archive, check=True)
    if subprocess.check_output(run + ['sha256sum', private + '/C.registry']).decode().split()[0] != journal:
        raise RuntimeError("Device journal differs from snapshot")
    subprocess.run(run + ['test', '-d', private + '/C'], check=True)
    subprocess.run(run + ['mv', '-T', private, 'files/machine'], check=True)
    print('Staged files/machine with matching journal')


if __name__ == '__main__':
    main()
