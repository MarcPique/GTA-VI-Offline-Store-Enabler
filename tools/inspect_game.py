#!/usr/bin/env python3
"""MIT. Read-only inspection of the user's local, plain ELF game executable.

Reports identity, hashes, load segments and offsets of a fixed set of research
markers. Does not extract game strings/code, decrypt containers, derive patches,
invoke natives or connect to the console.
"""
import argparse
import hashlib
import json
import mmap
from pathlib import Path
import re
import struct

TARGET_TITLE = 'PPSA38500'
TARGET_VERSION = '01.002.001'
FILE_LIMIT = 2 * 1024**3
MARKERS = ('pause_menu', 'pausemenu', 'frontend', 'storefront', 'catalogue',
           'catalog', 'commerce', 'entitlement', 'ultimate', 'vintage', 'store')


class InspectionError(ValueError):
    pass


def unique_keys(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise InspectionError('duplicate metadata key')
        result[key] = value
    return result


def metadata(path):
    path = Path(path)
    if path.stat().st_size > 256 * 1024:
        raise InspectionError('metadata exceeds 256 KiB')
    data = path.read_bytes()
    try:
        value = json.loads(data.decode('utf-8-sig'), object_pairs_hook=unique_keys)
    except (UnicodeError, json.JSONDecodeError) as error:
        raise InspectionError('invalid metadata JSON') from error
    if not isinstance(value, dict):
        raise InspectionError('metadata must be an object')
    title, version = value.get('titleId'), value.get('contentVersion')
    if title != TARGET_TITLE or version != TARGET_VERSION:
        raise InspectionError('local title/version does not match PPSA38500 / 01.002.001')
    return {'title_id': title, 'content_version': version,
            'param_sha256': hashlib.sha256(data).hexdigest(),
            'identity_source': 'local_metadata_only',
            'running_build_verified': False}


def elf_segments(handle, size):
    handle.seek(0)
    header = handle.read(64)
    if len(header) != 64 or header[:4] != b'\x7fELF':
        raise InspectionError('a plain ELF is required; encrypted or other containers are not processed')
    if header[4:7] != b'\x02\x01\x01':
        raise InspectionError('ELF64 little endian version 1 required')
    kind, machine, version, entry, phoff, _, _, ehsize, phsize, phnum, *_ = struct.unpack_from('<HHIQQQIHHHHHH', header, 16)
    if machine != 62 or version != 1 or ehsize != 64:
        raise InspectionError('invalid ELF header or non-x86-64 executable')
    if phsize != 56 or not 1 <= phnum <= 1024 or phoff < 64 or phoff + phnum * phsize > size:
        raise InspectionError('invalid ELF program-header table')
    segments = []
    for index in range(phnum):
        handle.seek(phoff + index * phsize)
        typ, flags, offset, address, _, filesz, memsz, alignment = struct.unpack('<IIQQQQQQ', handle.read(phsize))
        if offset > size or filesz > size - offset:
            raise InspectionError('segment exceeds file bounds')
        if typ != 1:
            continue
        if filesz > memsz or address + memsz >= 2**64:
            raise InspectionError('invalid load segment extent')
        if alignment not in (0, 1) and (alignment & (alignment - 1) or (address - offset) % alignment):
            raise InspectionError('invalid load segment alignment')
        segments.append({'index': index, 'file_offset': offset, 'file_size': filesz,
                         'virtual_address': address, 'memory_size': memsz,
                         'flags': flags, 'alignment': alignment})
    if not any(s['flags'] & 1 and s['file_size'] for s in segments):
        raise InspectionError('no file-backed executable load segment')
    return {'elf_type_raw': kind, 'machine': 'x86-64', 'entry': entry,
            'load_segments': segments}


def scan_markers(handle, segments):
    results = {name: {'count': 0, 'locations': [], 'truncated': False} for name in MARKERS}
    # Patterns are fixed project-owned words. No surrounding strings are exported.
    with mmap.mmap(handle.fileno(), 0, access=mmap.ACCESS_READ) as mapped:
        for encoding in ('ascii', 'utf-16-le', 'utf-16-be'):
            pattern = re.compile(b'|'.join(re.escape(x.encode(encoding)) for x in MARKERS), re.IGNORECASE)
            for match in pattern.finditer(mapped):
                name = match.group().decode(encoding).lower()
                found = results[name]
                found['count'] += 1
                if len(found['locations']) >= 32:
                    found['truncated'] = True
                    continue
                offset = match.start()
                addresses = [s['virtual_address'] + offset - s['file_offset'] for s in segments
                             if s['file_offset'] <= offset and match.end() <= s['file_offset'] + s['file_size']]
                found['locations'].append({'file_offset': offset, 'virtual_addresses': addresses,
                                           'encoding': encoding})
    return results


def inspect(game_root, elf_path=None):
    root = Path(game_root).resolve()
    identity = metadata(root / 'sce_sys/param.json')
    executable = Path(elf_path).resolve() if elf_path else root / 'eboot.bin'
    with executable.open('rb') as handle:
        size = executable.stat().st_size
        if not 64 <= size <= FILE_LIMIT:
            raise InspectionError('executable size outside supported range (64 bytes to 2 GiB)')
        before = executable.stat()
        structure = elf_segments(handle, size)
        handle.seek(0)
        digest = hashlib.file_digest(handle, 'sha256').hexdigest()
        markers = scan_markers(handle, structure['load_segments'])
        after = executable.stat()
        if (before.st_size, before.st_mtime_ns) != (after.st_size, after.st_mtime_ns):
            raise InspectionError('executable changed during inspection; discard this observation')
    return {'report_schema': 1, 'purpose': 'private_static_research',
            'identity': identity, 'executable_sha256': digest, 'executable_size': size,
            'elf': structure, 'markers': markers,
            'marker_counts_are_encoding_matches': True,
            'store_entrypoint_identified': False, 'price_renderer_identified': False,
            'license_checks_modified': False, 'game_code_exported': False,
            'warning': 'Encoding matches can overlap (especially UTF-16 LE/BE). Locations are research leads, not verified strings, functions or patch offsets.'}


def write_report(report, output, game_root, executable):
    output = Path(output).resolve()
    root = Path(game_root).resolve()
    executable = Path(executable).resolve()
    if output == executable or output.is_relative_to(root):
        raise InspectionError('output must be outside the game folder and cannot overwrite the executable')
    output.parent.mkdir(parents=True, exist_ok=True)
    # Refuse to overwrite existing data, including an alias/hard link to an input.
    with output.open('x', encoding='utf-8', newline='\n') as handle:
        json.dump(report, handle, ensure_ascii=True, indent=2)
        handle.write('\n')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--game-root', required=True, help='local folder containing sce_sys/param.json and eboot.bin')
    parser.add_argument('--elf', help='optional separate plain ELF from your own copy; no decryption is performed')
    parser.add_argument('--output', default='work/game-inspection.json', help='new private report outside the game folder')
    args = parser.parse_args()
    try:
        report = inspect(args.game_root, args.elf)
        executable = args.elf or Path(args.game_root) / 'eboot.bin'
        write_report(report, args.output, args.game_root, executable)
    except (OSError, ValueError, struct.error) as error:
        parser.exit(1, f'Inspection stopped: {error}\n')
    print('Read-only inspection complete. Report:', Path(args.output).resolve())
    print('Store opening and price display are NOT implemented or validated by this report.')


if __name__ == '__main__':
    main()
