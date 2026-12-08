#!/usr/bin/env python3
"""Exercise ROF member boundaries and malformed input with the host compiler."""
import os
from pathlib import Path
import struct
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]

def member(series, little=False, width=4):
    order = '<' if little else '>'
    header = bytearray(56)
    header[:4] = bytes.fromhex('deadface')
    struct.pack_into(order + 'H', header, 10, series)
    struct.pack_into(order + 'I', header, 28, 4)
    extra = b'\0' * 4 if little and series == 0xe9 else b''
    count = b'\0' * width
    trailer = b'\0' * (4 if series == 999 else 16)
    # A sync in code must not be interpreted as another member.
    return bytes(header) + extra + b'unit\0' + count + bytes.fromhex('deadface') + count + count + trailer

with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / 'rdump'
    src = root / 'DEVELOPMENT/rdump/rdump.c'
    subprocess.run([os.environ.get('CC', 'cc'), '-std=c11', '-Wall', '-Wextra', '-Werror',
                    str(src), '-o', str(exe)], check=True)
    for data in (member(249), member(999), member(9, True, 2), member(0xe9, True)):
        path = Path(tmp) / 'library.r'
        path.write_bytes(data + data)
        result = subprocess.run([str(exe), str(path)], capture_output=True)
        assert result.returncode == 0 and b'Members: 2' in result.stdout, result.stderr
        path.write_bytes(data[:-1])
        assert subprocess.run([str(exe), str(path)], capture_output=True).returncode != 0
    hdr = bytearray(member(999)[:56])
    tables = (b'unit\0' + struct.pack('>I', 1) + b'global\0' + struct.pack('>HI', 4, 17)
              + b'code' + struct.pack('>I', 1) + b'external\0' + struct.pack('>IHI', 1, 0xb8, 2)
              + struct.pack('>IHI', 1, 0x3c, 3) + struct.pack('>I', 0))
    path.write_bytes(bytes(hdr) + tables)
    result = subprocess.run([str(exe), str(path)], capture_output=True)
    assert result.returncode == 0 and b'global type=$0004 offset=$00000011' in result.stdout
    assert b'external: 1 references' in result.stdout and b'local type=$003c offset=$00000003' in result.stdout
    print('PASS ROF profiles, concatenated members, embedded sync and truncation')
    qlib = Path(tmp) / 'qlib'
    subprocess.run([os.environ.get('CC', 'cc'), '-std=c11', '-Wall', '-Wextra', '-Werror',
                    str(root / 'DEVELOPMENT/qlib/qlib.c'), '-o', str(qlib)], check=True)
    a, b = member(999), member(249).replace(b'unit\0', b'other\0', 1)
    first, second = Path(tmp) / 'a.r', Path(tmp) / 'b.r'
    first.write_bytes(a); second.write_bytes(b)
    archive, extracted, removed, replaced = (Path(tmp) / n for n in ('a.l', 'x.r', 'r.l', 'p.l'))
    def run(*args):
        return subprocess.run([str(qlib), *map(str, args)], capture_output=True)
    assert run('create', archive, first, second).returncode == 0
    assert archive.read_bytes() == a + b
    assert b'other' in run('list', archive).stdout
    assert run('extract', archive, 'other', extracted).returncode == 0 and extracted.read_bytes() == b
    assert run('remove', archive, 'unit', removed).returncode == 0 and removed.read_bytes() == b
    assert run('replace', archive, 'unit', second, replaced).returncode == 0 and replaced.read_bytes() == b + b
    replaced_last = Path(tmp) / 'last.l'
    assert run('replace', archive, 'other', first, replaced_last).returncode == 0 and replaced_last.read_bytes() == a + a
    added = Path(tmp) / 'added.l'
    assert run('add', first, second, added).returncode == 0 and added.read_bytes() == a + b
    assert run('create', archive, first).returncode != 0 and archive.read_bytes() == a + b
    bad = Path(tmp) / 'bad.l'
    assert run('extract', archive, 'missing', bad).returncode != 0 and not bad.exists()
    print('PASS qlib creation, listing, extraction, removal, replacement and failure handling')
