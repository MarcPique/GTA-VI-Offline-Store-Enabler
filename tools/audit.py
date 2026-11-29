#!/usr/bin/env python3
"""MIT. Check the publication allowlist and packed file integrity before release."""
import hashlib
import json
from pathlib import Path
import re
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parents[1]
PATTERNS = [re.compile(rb'gh[pousr]_[A-Za-z0-9]{30,}'),
            re.compile(rb'github_pat_[A-Za-z0-9_]{50,}'),
            re.compile(rb'-----BEGIN (?:RSA |OPENSSH |EC )?PRIVATE KEY-----'),
            re.compile(rb'sk-(?:proj-)?[A-Za-z0-9_-]{40,}')]
PROPRIETARY_EXTENSIONS = {'.rpf','.pkg','.pup','.sprx','.prx','.self','.sdat'}

def main():
    names=subprocess.check_output(['git','ls-files','--cached','--others','--exclude-standard'],cwd=ROOT,text=True).splitlines()
    names=sorted(set(names))
    for name in names:
        path=ROOT/name
        assert path.is_file(),f'missing source: {name}'
        assert path.suffix.lower() not in PROPRIETARY_EXTENSIONS,name
        assert path.name != '.env',name
        assert not any(pattern.search(path.read_bytes()) for pattern in PATTERNS),f'possible secret: {name}'
    for archive in (ROOT/'dist').rglob('*.zip'):
        with zipfile.ZipFile(archive) as z:
            manifest=json.loads(z.read('INTEGRITY.json'))
            assert set(z.namelist())==set(manifest)|{'INTEGRITY.json'}
            for name,digest in manifest.items():
                assert not name.startswith('/') and '..' not in Path(name).parts,name
                assert hashlib.sha256(z.read(name)).hexdigest()==digest,name
                assert Path(name).suffix.lower() not in PROPRIETARY_EXTENSIONS,name
                assert not any(pattern.search(z.read(name)) for pattern in PATTERNS),f'possible packed secret: {name}'
            assert 'third_party/sdk-source.tar.gz' in manifest
    print(f'Publication audit OK: {len(names)} source files; package integrity verified; no credential patterns or proprietary game-file extensions detected.')

if __name__ == '__main__': main()
