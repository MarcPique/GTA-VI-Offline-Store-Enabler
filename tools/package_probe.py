#!/usr/bin/env python3
"""MIT. Separate diagnostic distribution with complete corresponding source."""
import hashlib
import json
from pathlib import Path
import shutil
import zipfile
from build_probe import NAME, ROOT
from verify_elf import verify

def main():
    elf=ROOT/'build'/f'{NAME}.elf';verify(elf)
    dist=ROOT/'dist/probe';dist.mkdir(parents=True,exist_ok=True)
    files={}
    for directory in ['src','include','diagnostics','web','tools','tests','docs','examples','.github','licenses']:
        for path in (ROOT/directory).rglob('*'):
            if path.is_file() and '__pycache__' not in path.parts and path.suffix!='.pyc':
                files[path.relative_to(ROOT).as_posix()]=path.read_bytes()
    for name in ['README.md','INSTALL.md','CHANGELOG.md','LICENSE','THIRD_PARTY_NOTICES.md','MODLOG.md','MODDING_PLAN.md','Makefile','build.sh','catalog.json','config.ini','.gitattributes','.gitignore']:
        files[name]=(ROOT/name).read_bytes()
    source=ROOT/'third_party/sdk-source.tar.gz'
    if not source.is_file():raise SystemExit('missing SDK corresponding source')
    files['third_party/sdk-source.tar.gz']=source.read_bytes()
    files[f'ps5_autoloader/{NAME}.elf']=elf.read_bytes()
    files['STORE_PROBE.md']=(ROOT/'docs/STORE_PROBE.md').read_bytes()
    for name in ['probe-build-info.json','probe-elf-report.json','test-results.txt']:
        files['verification/'+name]=(ROOT/'build'/name).read_bytes()
    manifest={name:hashlib.sha256(data).hexdigest() for name,data in sorted(files.items())}
    files['INTEGRITY.json']=(json.dumps(manifest,indent=2)+'\n').encode()
    archive=dist/f'{NAME}.zip'
    with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
        for name,data in sorted(files.items()):
            info=zipfile.ZipInfo(name,date_time=(2026,11,29,0,0,0))
            info.compress_type=zipfile.ZIP_DEFLATED
            info.external_attr=(0o755 if name.endswith('.sh') else 0o644)<<16
            z.writestr(info,data)
    shutil.copy2(elf,dist/elf.name)
    shutil.copy2(ROOT/'docs/STORE_PROBE.md',dist/'STORE_PROBE.md')
    sums=[hashlib.sha256((dist/name).read_bytes()).hexdigest()+'  '+name
          for name in [elf.name,archive.name,'STORE_PROBE.md']]
    (dist/'PROBE-SHA256SUMS.txt').write_text('\n'.join(sums)+'\n',encoding='utf-8')
    with zipfile.ZipFile(archive) as z:
        assert set(z.namelist())==set(files)
        for name,digest in manifest.items():assert hashlib.sha256(z.read(name)).hexdigest()==digest
    print('Packaged and verified:',archive)

if __name__=='__main__':main()
