#!/usr/bin/env python3
"""MIT. Build the separate read-only PS5 state probe with digest-only guards."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
from build import ROOT, SDK_SHA256, run

NAME = 'GTA-VI-Store-Probe-01.002.001'
PROFILE = ROOT / 'diagnostics/profile-01.002.001.json'

def generate_profile(path=PROFILE):
    profile = json.loads(Path(path).read_text(encoding='utf-8'))
    if (profile['profile_schema'], profile['title_id'], profile['game_version'], profile['firmware']) != (1, 'PPSA38500', '01.002.001', '13.60'):
        raise ValueError('unexpected target profile')
    if profile['physical_ps5_verified'] is not False:
        raise ValueError('physical verification has not been performed')
    guards = profile['guards']
    if len(guards) != 3:
        raise ValueError('expected three independent guards')
    lines = ['/* Generated from original digest-only profile; MIT. */', 'static const ProbeGuard probe_guards[] = {']
    for guard in guards:
        rva, size = guard['rva'], guard['size']
        digest = bytes.fromhex(guard['sha256'])
        if not 0 < rva < 0x10000000 or size != 64 or len(digest) != 32:
            raise ValueError('invalid guard')
        lines.append('  {UINT64_C(0x%x),%d,{%s}},' % (rva,size,','.join('0x%02x'%x for x in digest)))
    lines.append('};')
    layout = profile['layout']
    values = [layout[key] for key in ['catalog_rva','binding_rva','vtable_rva','request_offset','secondary_offset','phase_offset']]
    if any(type(value) is not int or not 0 < value < 0x10000000 for value in values):
        raise ValueError('invalid layout')
    lines.append('static const ProbeLayout probe_layout = {' + ','.join('0x%x'%value for value in values) + '};')
    out = ROOT/'build';out.mkdir(exist_ok=True)
    (out/'probe_profile.h').write_text('\n'.join(lines)+'\n',encoding='utf-8')

def main():
    p=argparse.ArgumentParser()
    p.add_argument('--sdk',default=os.environ.get('PS5_PAYLOAD_SDK'))
    p.add_argument('--cc',default=os.environ.get('CC','clang'))
    p.add_argument('--ld',default='ld.lld')
    a=p.parse_args()
    if not a.sdk:p.error('pass --sdk or PS5_PAYLOAD_SDK')
    sdk=Path(a.sdk).resolve()
    if not (sdk/'target/lib/crt1.o').is_file():p.error('SDK missing crt1.o')
    generate_profile()
    sources=['src/json.c','src/core.c','src/platform.c','diagnostics/probe_core.c','diagnostics/sha256.c','diagnostics/probe_main.c']
    objects=[]
    for source in sources:
        obj=ROOT/'build'/('probe-'+Path(source).stem+'.ps5.o')
        run([a.cc,'-std=c11','-O2','-Wall','-Wextra','-Werror','-Iinclude','-Idiagnostics','-Ibuild',
             '-DSTORE_PS5','-target','x86_64-sie-ps5','-isysroot',sdk,'-isystem',sdk/'target/include',
             '-fPIC','-fno-stack-protector','-fno-plt','-femulated-tls','-fvisibility-nodllstorageclass=default',
             '-c',source,'-o',obj])
        objects.append(obj)
    elf=ROOT/'build'/f'{NAME}.elf'
    run([a.ld,'-m','elf_x86_64','-pie','--eh-frame-hdr','-z','max-page-size=0x4000','--hash-style=gnu',
         '-T',sdk/'ldscripts/elf_x86_64.x','-o',elf,sdk/'target/lib/crt1.o',*objects,
         '-L',sdk/'target/lib','--start-group','-lc','-lkernel_web','-lSceLibcInternal','-lSceNet','--end-group'])
    report={'target':'x86_64-sie-ps5','sdk':'ps5-payload-dev/sdk v0.50',
            'sdk_commit':'4122b714c7e7a9449d403812b9d640bf7a55af3f','sdk_archive_sha256':SDK_SHA256,
            'compiler':subprocess.check_output([a.cc,'--version'],text=True).splitlines()[0],
            'elf_sha256':hashlib.sha256(elf.read_bytes()).hexdigest(),
            'profile_sha256':hashlib.sha256(PROFILE.read_bytes()).hexdigest(),
            'physical_ps5_tested':False,'game_integration':False,'opens_store':False,'writes_to_game':False}
    (ROOT/'build/probe-build-info.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    run([sys.executable,'tools/verify_elf.py',elf])

if __name__=='__main__':main()
