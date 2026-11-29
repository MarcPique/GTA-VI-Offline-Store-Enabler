#!/usr/bin/env python3
"""MIT. Fetch a pinned public SDK and its corresponding source archive."""
import argparse
import hashlib
from pathlib import Path
import urllib.request
import zipfile
from build import SDK_SHA256

COMMIT = '4122b714c7e7a9449d403812b9d640bf7a55af3f'
URL = 'https://github.com/ps5-payload-dev/sdk/releases/download/v0.50/ps5-payload-sdk.zip'
SOURCE = f'https://codeload.github.com/ps5-payload-dev/sdk/tar.gz/{COMMIT}'

def download(url, path):
    with urllib.request.urlopen(url, timeout=90) as response:
        data = response.read(64*1024*1024)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)
    return data

def main():
    p = argparse.ArgumentParser()
    p.add_argument('--destination', default='build/sdk')
    p.add_argument('--source-out', default='third_party/sdk-source.tar.gz')
    a = p.parse_args()
    destination = Path(a.destination).resolve()
    archive = destination.parent / 'ps5-payload-sdk-v0.50.zip'
    data = archive.read_bytes() if archive.exists() else download(URL, archive)
    if hashlib.sha256(data).hexdigest() != SDK_SHA256:
        raise SystemExit('SDK SHA256 mismatch; refusing to extract')
    destination.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(archive) as z:
        for member in z.infolist():
            target = (destination/member.filename).resolve()
            if not target.is_relative_to(destination):
                raise SystemExit('unsafe archive member')
        z.extractall(destination)
    source = Path(a.source_out)
    data = download(SOURCE, source)
    source.with_suffix('.gz.sha256').write_text(hashlib.sha256(data).hexdigest()+'  '+source.name+'\n')
    print('SDK v0.50 verified:', destination/'ps5-payload-sdk')
    print('Corresponding source:', source)

if __name__ == '__main__': main()
