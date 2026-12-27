#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Build the NDK shader compiler and the pinned CPU core for Android."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import build_fex_host as host

OUT = ROOT / 'build/android/fex'
SOURCE = OUT / 'source'
BUILD = OUT / 'arm64-v8a'


def main():
    sdk = Path(os.environ['ANDROID_HOME'])
    cmake = sdk / 'cmake/3.31.6/bin'
    ndk = sdk / 'ndk/29.0.14206865'
    shaderc = ROOT / 'build/android/shaderc'
    shaderc.mkdir(parents=True, exist_ok=True)
    subprocess.run([ndk / 'ndk-build', '-j4', 'NDK_PROJECT_PATH=null',
                    f'APP_BUILD_SCRIPT={ndk}/sources/third_party/shaderc/Android.mk',
                    'APP_STL=c++_static', 'APP_ABI=arm64-v8a', 'APP_PLATFORM=android-35',
                    f'NDK_OUT={shaderc}/obj', f'NDK_LIBS_OUT={shaderc}/libs',
                    'libshaderc_combined'], cwd=shaderc, check=True)
    build_core(cmake, ndk)
    prepare_dos()
    build_win16(cmake, ndk)
    import native_app
    import runner_windows
    import arm64_sdk
    generated = OUT.parent / 'generated'
    generated.mkdir(exist_ok=True)
    arm64_sdk.write_if_changed(generated / 'arm64_api_table.inc', arm64_sdk.table(arm64_sdk.load()))
    with (OUT.parent / 'runtime.cmake').open('w') as stream:
        print('target_compile_options(runtime PRIVATE', *runner_windows.FLAGS, ')', file=stream)
        print('target_sources(runtime PRIVATE ${root}/src/fiber_aarch64.S', file=stream)
        for name in native_app.sources:
            print(f'    "${{root}}/src/{name}.cpp"', file=stream)
        print(')', file=stream)


def build_win16(cmake, ndk):
    """Reuse the desktop's secondary x86 engine for segmented Win16 calls."""
    import build_unicorn_host as uc
    from unicorn_dependencies import ensure
    ensure('unicorn')
    folder = OUT.parent / 'unicorn'
    source = folder / 'source'
    build = folder / 'arm64-v8a'
    patched = uc.patched_sources()
    key = uc.identity(patched)
    stamp = folder / 'prepared'
    if not source.is_dir() or not stamp.is_file() or stamp.read_text() != key:
        stamp.unlink(missing_ok=True)
        uc.clone_tree(source)
        for name, body in patched.items():
            (source / name).write_text(body)
        stamp.write_text(key)
    subprocess.run([cmake / 'cmake', '-S', source, '-B', build, '-G', 'Ninja',
                    '-DCMAKE_BUILD_TYPE=Release', '-DUNICORN_ARCH=x86', '-DBUILD_SHARED_LIBS=OFF',
                    '-DUNICORN_BUILD_TESTS=OFF', '-DUNICORN_INSTALL=OFF',
                    '-DANDROID_ABI=arm64-v8a', '-DANDROID_PLATFORM=android-35',
                    f'-DCMAKE_MAKE_PROGRAM={cmake}/ninja',
                    f'-DCMAKE_TOOLCHAIN_FILE={ndk}/build/cmake/android.toolchain.cmake'], check=True)
    subprocess.run([cmake / 'ninja', '-C', build, '-j4', 'unicorn'], check=True)


def prepare_dos():
    import build_dosbox_pure as dos
    from unicorn_dependencies import ensure
    ensure('dosbox-pure')
    folder = OUT.parent / 'dosbox'
    source = folder / 'source'
    patched = dos.patched_sources()
    key = dos.identity(patched)
    stamp = folder / 'prepared'
    if not source.is_dir() or not stamp.is_file() or stamp.read_text() != key:
        stamp.unlink(missing_ok=True)
        dos.prepare_tree(source, patched)
        stamp.write_text(key)
    with (folder / 'core.cmake').open('w') as stream:
        print('target_sources(dosbox PRIVATE', file=stream)
        for name in dos.sources():
            print(f'    "${{core}}/{name}"', file=stream)
        print(')', file=stream)
        print(f'target_compile_definitions(runtime PRIVATE NEO98_DOS_CORE_ID="android-normal-{key[:12]}")', file=stream)
    exports = ' '.join(name[1:] + ';' for name in dos.EXPORTS)
    (folder / 'exports.map').write_text('{ global: ' + exports + ' local: *; };\n')


def build_core(cmake, ndk):
    inputs = [host.PINS, *sorted(host.PATCHES.glob('*.patch')), HERE / 'fex.patch']
    stamp = OUT / 'source.sha256'
    digest = hashlib.sha256(b''.join(path.read_bytes() for path in inputs)).hexdigest()
    if not SOURCE.is_dir() or not stamp.exists() or stamp.read_text() != digest:
        stamp.unlink(missing_ok=True)
        host.prepare_source(SOURCE, OUT)
        subprocess.run(['patch', '-p1', '-i', HERE / 'fex.patch'], cwd=SOURCE, check=True)
        stamp.write_text(digest)
    subprocess.run([cmake / 'cmake', '-S', SOURCE, '-B', BUILD, *host.core_arguments(),
                    '-DTUNE_CPU=none', '-DANDROID_ABI=arm64-v8a', '-DANDROID_PLATFORM=android-35',
                    f'-DCMAKE_MAKE_PROGRAM={cmake}/ninja',
                    f'-DCMAKE_TOOLCHAIN_FILE={ndk}/build/cmake/android.toolchain.cmake'], check=True)
    subprocess.run([cmake / 'ninja', '-C', BUILD, '-j4', *host.TARGETS], check=True)
    with (OUT / 'core.cmake').open('w') as out:
        for directory in host.include_directories(SOURCE, BUILD):
            print(f'target_include_directories(fex SYSTEM PRIVATE "{directory}")', file=out)
        for archive in host.LIBRARIES:
            print(f'target_link_libraries(fex PUBLIC "{BUILD / archive}")', file=out)


if __name__ == '__main__':
    main()
