#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Check boot order and CD data persistence with desktop QEMU."""
from pathlib import Path
import tempfile
import subprocess
import os


def run(root, floppy, event):
    args = ['qemu-system-i386', '-M', 'pc', '-accel', 'tcg', '-cpu', 'pentium2',
            '-m', '128', '-smp', '1', '-vga', 'cirrus', '-nic', 'none',
            '-display', 'none', '-no-reboot', '-serial', 'stdio', '-monitor', 'none',
            '-drive', 'file=disk.raw,format=raw,if=ide,index=0',
            '-drive', 'file=test.iso,format=raw,media=cdrom,if=ide,index=2,readonly=on']
    if floppy:
        args += ['-drive', 'file=floppy.img,format=raw,if=floppy,index=0', '-boot', 'once=a,order=c']
    else:
        args += ['-boot', 'order=c']
    result = subprocess.run(args, cwd=root, check=True, stdout=subprocess.PIPE, timeout=15)
    print(result.stdout.strip().decode())
    if result.stdout.strip() != b'NEO98_PROBE_' + event:
        raise RuntimeError('Unexpected COM1 response')


def main():
    boot = Path('build/android/probe/assets/boot.bin').read_bytes()
    if len(boot) != 512 or boot[-2:] != b'\x55\xaa':
        raise ValueError('Bad boot sector')
    with tempfile.TemporaryDirectory() as work:
        root = Path(work)
        disk = root / 'disk.raw'
        sector = b'NE98' + os.urandom(2044)
        (root / 'floppy.img').write_bytes(boot.ljust(1440 * 1024, b'\0'))
        (root / 'test.iso').write_bytes(bytes(21 * 2048) + sector + bytes(10 * 2048))
        with disk.open('wb') as stream:
            stream.write(boot)
            stream.truncate(2 << 30)
        run(root, True, b'FLOPPY_CD_WRITE')
        run(root, False, b'IDE_CD_READ')
        with disk.open('rb') as stream:
            stream.seek(512)
            if stream.read(2048) != sector:
                raise RuntimeError('CD block mismatch')
        with disk.open('r+b') as stream:
            stream.seek(2559)
            stream.write(bytes([sector[-1] ^ 1]))
        run(root, False, b'FAIL')


if __name__ == '__main__':
    main()
