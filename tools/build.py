#!/usr/bin/env python3
"""MIT. Build original C sources with the public SDK; no proprietary SDK required."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
SOURCES = ['src/json.c', 'src/core.c', 'src/platform.c', 'src/main.c']
SDK_SHA256 = '2993a69e52fea04a32bf1753318fc60b3f918ab635bdf946870e7d1849557bb2'

def run(args):
    print('+', ' '.join(map(str, args)), flush=True)
    subprocess.run(list(map(str, args)), check=True, cwd=ROOT)

def generate():
    out = ROOT / 'build'
    out.mkdir(exist_ok=True)
    data = (ROOT / 'web/index.html').read_bytes()
    (out / 'ui.h').write_text('/* Generated from web/index.html; MIT */\n'
        'static const unsigned char ui_html[] = {' + ','.join(str(x) for x in data) + '};\n'
        'static const size_t ui_html_size = sizeof ui_html;\n', encoding='utf-8')

def main():
    p = argparse.ArgumentParser()
    p.add_argument('--target', choices=['ps5', 'host'], default='ps5')
    p.add_argument('--sdk', default=os.environ.get('PS5_PAYLOAD_SDK'))
    p.add_argument('--cc', default=os.environ.get('CC', 'clang'))
    p.add_argument('--ld', default='ld.lld')
    p.add_argument('--sanitize', action='store_true', help='host ASan/UBSan (Linux)')
    a = p.parse_args()
    generate()
    flags = ['-std=c11', '-O2', '-Wall', '-Wextra', '-Werror', '-Iinclude', '-Ibuild']
    if a.target == 'host':
        target = ROOT / 'build' / ('offline-store.exe' if os.name == 'nt' else 'offline-store')
        flags += ['-D_CRT_SECURE_NO_WARNINGS'] if os.name == 'nt' else ['-D_POSIX_C_SOURCE=200809L']
        if a.sanitize:
            flags += ['-fsanitize=address,undefined', '-fno-omit-frame-pointer', '-g']
        run([a.cc, *flags, *SOURCES, '-o', target, *(['-lws2_32'] if os.name == 'nt' else [])])
        run([a.cc, *flags, 'src/json.c', 'src/core.c', 'tests/core_test.c', '-o',
             ROOT / 'build' / ('core-tests.exe' if os.name == 'nt' else 'core-tests')])
        run([a.cc, *flags, '-Idiagnostics', 'diagnostics/probe_core.c', 'diagnostics/sha256.c',
             'tests/probe_test.c', '-o', ROOT / 'build' / ('probe-tests.exe' if os.name == 'nt' else 'probe-tests')])
        return
    if not a.sdk:
        p.error('set PS5_PAYLOAD_SDK or pass --sdk')
    sdk = Path(a.sdk).resolve()
    if not (sdk / 'target/lib/crt1.o').is_file():
        p.error('SDK missing target/lib/crt1.o')
    objects = []
    for src in SOURCES:
        obj = ROOT / 'build' / (Path(src).stem + '.ps5.o')
        run([a.cc, *flags, '-DSTORE_PS5', '-target', 'x86_64-sie-ps5',
            '-isysroot', sdk, '-isystem', sdk / 'target/include', '-fPIC',
            '-fno-stack-protector', '-fno-plt', '-femulated-tls',
            '-fvisibility-nodllstorageclass=default', '-c', src, '-o', obj])
        objects.append(obj)
    elf = ROOT / 'build/GTA-VI-Offline-Store-01.002.001.elf'
    run([a.ld, '-m', 'elf_x86_64', '-pie', '--eh-frame-hdr', '-z', 'max-page-size=0x4000',
        '--hash-style=gnu', '-T', sdk / 'ldscripts/elf_x86_64.x', '-o', elf,
        sdk / 'target/lib/crt1.o', *objects, '-L', sdk / 'target/lib',
        '--start-group', '-lc', '-lkernel_web', '-lSceLibcInternal', '-lSceNet', '--end-group'])
    run([sys.executable, 'tools/verify_elf.py', elf])
    report = {'target': 'x86_64-sie-ps5', 'sdk': 'ps5-payload-dev/sdk v0.50',
              'sdk_commit': '4122b714c7e7a9449d403812b9d640bf7a55af3f',
              'sdk_archive_sha256': SDK_SHA256,
              'compiler': subprocess.check_output([a.cc, '--version'], text=True).splitlines()[0],
              'elf_sha256': hashlib.sha256(elf.read_bytes()).hexdigest(),
              'physical_ps5_tested': False, 'game_integration': False}
    (ROOT / 'build/build-info.json').write_text(json.dumps(report, indent=2)+'\n', encoding='utf-8')

if __name__ == '__main__':
    main()
