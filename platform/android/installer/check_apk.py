#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Validate the installer APK before side-loading. Only report the affected file on failure."""
from pathlib import Path
import io
import re
import sys
import zipfile

ROOT = Path(__file__).resolve().parents[3]
KEY = re.compile(rb'(?i)\b[A-Z0-9]{5}(?:-[A-Z0-9]{5}){4}\b')


def require(ok, message):
    if not ok:
        raise ValueError(message)


def check(zip_file):
    require(zip_file.testzip() is None, 'Bad CRC')
    for item in zip_file.namelist():
        require(not item.lower().endswith(('.iso', '.img', '.raw', '.registry', 'msbatch.inf',
                                            'msbatch.ini', '.secret', '.key', '.jks', '.pem')),
                f'Unexpected private media or credential file in {item}')
        if item.endswith(('.dex', '.py', '.json', '.xml', '.txt', '.EXE')):
            require(not KEY.search(zip_file.read(item)),
                    f'Possible product key in {item}')


def verify(file):
    with zipfile.ZipFile(file) as apk:
        check(apk)
        native = 'lib/arm64-v8a/'
        for binary in ['libsetupworker.so', 'libvm.so', 'libmtools.so', 'libcabextract.so', 'libneo98.so']:
            require(apk.read(native + binary)[:4] == b'\x7fELF', f'Bad native binary {binary}')
        with zipfile.ZipFile(io.BytesIO(apk.read('assets/installer.zip'))) as assets:
            check(assets)
            links = assets.read('links.txt').decode().splitlines()
            for row in links:
                alias, name = row.split()
                require(native + name in apk.namelist(), f'Unresolved {name}')
                require(not alias.startswith('/') and '..' not in alias.split('/'), 'Bad alias')
            require(assets.read('tools/WIZARD.EXE').startswith(b'MZ'), 'Missing wizard')
            for name in assets.namelist():
                if name.startswith('tools/') and name.endswith(('.py', '.json')):
                    source = Path(__file__).with_name('install.py') if name == 'tools/install.py' else ROOT/name
                    require(assets.read(name) == source.read_bytes(), 'Stale asset ' + name)
            print(f'{file.name}: setup scripts, guest helper, {len(links)} native aliases and privacy checks passed')


if __name__ == '__main__':
    for argument in sys.argv[1:]:
        verify(Path(argument))
