#!/usr/bin/env python3
"""MIT. Whitelisted source + runtime packaging; never bundle the host executable or SDK binaries."""
import hashlib
import json
from pathlib import Path
import shutil
import zipfile
from verify_elf import verify

ROOT = Path(__file__).resolve().parents[1]
NAME = 'GTA-VI-Offline-Store-01.002.001'

def main():
    elf = ROOT/'build'/f'{NAME}.elf'
    verify(elf)
    source = ROOT/'third_party/sdk-source.tar.gz'
    if not source.is_file(): raise SystemExit('missing SDK corresponding source; run tools/fetch_sdk.py')
    dist = ROOT/'dist'; dist.mkdir(exist_ok=True)
    shutil.copy2(elf,dist/elf.name)
    files = {}
    for directory in ['src','include','web','tools','tests','docs','examples','.github','licenses','diagnostics']:
        for path in (ROOT/directory).rglob('*'):
            if path.is_file() and '__pycache__' not in path.parts and path.suffix != '.pyc':
                files[path.relative_to(ROOT).as_posix()] = path.read_bytes()
    for name in ['README.md','INSTALL.md','CHANGELOG.md','LICENSE','THIRD_PARTY_NOTICES.md','MODLOG.md','MODDING_PLAN.md','Makefile','build.sh','catalog.json','config.ini','.gitattributes','.gitignore']:
        files[name]=(ROOT/name).read_bytes()
    files[f'ps5_autoloader/{NAME}.elf'] = elf.read_bytes()
    files['ps5_autoloader/autoload.example.txt'] = (elf.name+'\n').encode()
    files['data/gta-vi-offline-store/catalog.json']=(ROOT/'catalog.json').read_bytes()
    files['data/gta-vi-offline-store/config.ini']=(ROOT/'config.ini').read_bytes()
    files['third_party/sdk-source.tar.gz'] = source.read_bytes()
    for name in ['build-info.json','elf-report.json','test-results.txt']:
        path=ROOT/'build'/name
        if not path.is_file(): raise SystemExit(f'missing verification evidence: {path.name}')
        files[f'verification/{name}']=path.read_bytes()
    manifest={name:hashlib.sha256(data).hexdigest() for name,data in sorted(files.items())}
    files['INTEGRITY.json']=(json.dumps(manifest,indent=2)+'\n').encode()
    with zipfile.ZipFile(dist/f'{NAME}.zip','w',zipfile.ZIP_DEFLATED) as z:
        for name,data in sorted(files.items()):
            info=zipfile.ZipInfo(name,date_time=(2026,11,29,0,0,0))
            info.compress_type=zipfile.ZIP_DEFLATED
            info.external_attr=(0o755 if name.endswith('.sh') else 0o644)<<16
            z.writestr(info,data)
    # Installation instructions must also be independently accessible as a release asset.
    shutil.copy2(ROOT/'INSTALL.md',dist/'INSTALL.md')
    sums=[]
    for name in [f'{NAME}.elf',f'{NAME}.zip','INSTALL.md']:
        sums.append(hashlib.sha256((dist/name).read_bytes()).hexdigest()+'  '+name)
    (dist/'SHA256SUMS.txt').write_text('\n'.join(sums)+'\n')
    with zipfile.ZipFile(dist/f'{NAME}.zip') as z:
        for name,digest in manifest.items():
            assert hashlib.sha256(z.read(name)).hexdigest()==digest
    print('Packaged and verified:',dist/f'{NAME}.zip')

if __name__ == '__main__': main()
