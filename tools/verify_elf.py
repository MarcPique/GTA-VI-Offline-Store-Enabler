#!/usr/bin/env python3
"""MIT. Structural checks with the Python standard library (not runtime validation)."""
import json
from pathlib import Path
import struct
import sys

def verify(path):
    data = Path(path).read_bytes()
    assert data[:4] == b'\x7fELF', 'not ELF'
    assert data[4:6] == b'\x02\x01', 'requires ELF64 little endian'
    h = struct.unpack_from('<HHIQQQIHHHHHH', data, 16)
    kind, machine, _, entry, phoff, _, _, _, phsize, phnum, *_ = h
    assert kind == 3 and machine == 62, 'requires ET_DYN x86-64'
    assert phsize == 56 and phoff + phnum * phsize <= len(data)
    loads, dynamic, interpreter = [], None, False
    for i in range(phnum):
        ph = struct.unpack_from('<IIQQQQQQ', data, phoff+i*phsize)
        typ, flags, off, addr, _, filesz, memsz, align = ph
        assert off + filesz <= len(data)
        if typ == 1:
            assert filesz <= memsz and align == 0x4000
            assert (off - addr) % align == 0
            loads.append((addr, memsz, off, filesz, flags))
        elif typ == 2:
            dynamic = (off, filesz)
        elif typ == 3:
            interpreter = True
    assert loads and not interpreter and dynamic
    assert any(a <= entry < a+s and flags & 1 for a,s,_,_,flags in loads), 'entry outside executable load segment'
    tags = {}
    needed = []
    off, size = dynamic
    for p in range(off, off+size, 16):
        tag, val = struct.unpack_from('<qQ', data, p)
        if tag == 0: break
        if tag == 1: needed.append(val)
        else: tags[tag] = val
    def file_offset(address):
        for a,_,o,s,_ in loads:
            if a <= address < a+s: return o+address-a
        raise AssertionError('dynamic pointer outside file-backed segments')
    strings = file_offset(tags[5])
    def get_string(n):
        begin = strings+n
        return data[begin:data.index(0,begin)].decode('ascii')
    dependencies = [get_string(n) for n in needed]
    allowed = {'libkernel_web.sprx', 'libSceLibcInternal.sprx', 'libSceNet.sprx'}
    assert set(dependencies) <= allowed, f'unexpected dependencies: {dependencies}'
    result = {'format':'ELF64 little endian', 'machine':'AMD x86-64', 'type':'ET_DYN',
              'entry':hex(entry), 'load_segments':len(loads), 'alignment':16384,
              'dependencies':dependencies, 'runtime_verified':False}
    return result

if __name__ == '__main__':
    print(json.dumps(verify(sys.argv[1]), indent=2))
