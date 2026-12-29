#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Stage Android's private, arm64-only setup toolkit under ignored build output."""
import ast
import hashlib
import importlib.util
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
import urllib.request
import zipfile

SOURCE = Path(__file__).resolve().parent
REPO = SOURCE.parents[2]
TOOLS = REPO / 'tools'
WORK = REPO / 'build/android'
sys.path.insert(0, str(TOOLS))
import build_setup_helper


def assistant():
    # Keep a single list of setup modules for both packages.
    module = ast.parse((TOOLS / 'mac_app.py').read_text())
    for node in module.body:
        if isinstance(node, ast.Assign) and node.targets[0].id == 'SETUP_FILES':
            return ast.literal_eval(node.value)
    raise RuntimeError('Missing setup module list')


# Python.org Android embeddable distribution, local experiment on ARM64.
CPYTHON = 'https://www.python.org/ftp/python/3.14.9/python-3.14.9-aarch64-linux-android.tar.gz'
PYTHON_SHA256 = "e2601ffefb36bd34f49e8743d7ba3dad793bb4478fe879d45773311868b85cc5"


def python_prefix():
    archive = WORK / 'python-arm64.tar.gz'
    if not archive.exists():
        with urllib.request.urlopen(CPYTHON, timeout=180) as response:
            payload = response.read()
        if hashlib.sha256(payload).hexdigest() != PYTHON_SHA256:
            raise RuntimeError("Bad CPython download")
        archive.write_bytes(payload)
    if hashlib.sha256(archive.read_bytes()).hexdigest() != PYTHON_SHA256:
        raise RuntimeError("Wrong Android Python archive")
    output = WORK / 'cpython'
    if not (output / 'prefix/lib/libpython3.14.so').is_file():
        with tarfile.open(archive, 'r:gz') as package:
            package.extractall(output, filter='data')
    return output / 'prefix'


def toolkit():
    # The boot-sector check and installer use the same BIOS and native dependencies.
    path = SOURCE.parent / 'setup-probe/prepare.py'
    module = importlib.util.spec_from_file_location('setup_packages', path)
    deps = importlib.util.module_from_spec(module)
    module.loader.exec_module(deps)
    original = Path.cwd()
    try:
        os.chdir(WORK)
        deps.prepare((SOURCE / 'packages.txt').read_text().splitlines())
    finally:
        os.chdir(original)


def main():
    WORK.mkdir(exist_ok=True, parents=True)
    toolkit()
    base = WORK / 'installer'
    lib = base / 'jniLibs/arm64-v8a'
    assets = base / 'assets'
    for folder in (lib, assets):
        if folder.is_dir():
            shutil.rmtree(folder)
        folder.mkdir(parents=True)
    prefix = python_prefix()
    python = 'python3.14'
    sdk = Path(os.environ['ANDROID_HOME'])
    ndk = next((sdk / 'ndk').glob('29.*/toolchains/llvm/prebuilt/*/bin'))
    vm = WORK / 'probe'
    for file in (vm / 'lib/arm64-v8a').glob('*.so'):
        shutil.copyfile(file, lib / file.name)
    shutil.copyfile(prefix / 'lib/libpython3.14.so', lib / 'libpython3.14.so')
    subprocess.run([ndk / 'aarch64-linux-android35-clang', '-O2', '-Wl,-z,max-page-size=16384',
                    '-I', prefix / 'include' / python, SOURCE / 'worker.c', '-L', lib,
                    '-lpython3.14', '-o', lib/'libsetupworker.so'], check=True)
    links = (vm / 'assets/libs.txt').read_text()
    aliases = {'qemu-system-i386':'vm', 'cabextract':'cabextract',
               **dict.fromkeys(['mdir', 'mcopy', 'mmd', 'mdel', 'mformat'], 'mtools')}
    for name, tool in aliases.items():
        links += f'bin/{name} lib{tool}.so\n'
    helper = base/'WIZARD.EXE'
    build_setup_helper.build(helper)
    with zipfile.ZipFile(assets/'installer.zip','w',zipfile.ZIP_DEFLATED) as out:
        for name in assistant():
            out.write(TOOLS/name,'tools/'+name)
        out.write(SOURCE/'install.py','tools/install.py')
        out.write(helper,'tools/WIZARD.EXE')
        for file in (TOOLS/'freedos_boot').glob('*'):
            if file.is_file():
                out.write(file,'tools/freedos_boot/'+file.name)
        for file in (vm/'assets').glob('*.bin'):
            if file.name != 'boot.bin':
                out.write(file,'share/qemu/'+file.name)
        std = prefix/'lib'/python
        for file in std.rglob('*.py'):
            if not set(file.relative_to(std).parts) & {'test','tests','idlelib','ensurepip','tkinter','turtledemo','unittest','venv','site-packages'}:
                out.write(file,file.relative_to(prefix))
        for file in (std/'lib-dynload').glob('*.so'):
            name = file.name.split('.')[0]
            if name.startswith(('_test','xx','_xx')) or name in ('_ctypes','_sqlite3','_ssl','_hashlib','_hmac','_tkinter'):
                continue
            native = 'libpyext_'+name+'.so'
            shutil.copyfile(file,lib/native)
            links += f'lib/{python}/lib-dynload/{name}.so {native}\n'
        out.writestr('links.txt',links)


if __name__ == '__main__':
    main()
