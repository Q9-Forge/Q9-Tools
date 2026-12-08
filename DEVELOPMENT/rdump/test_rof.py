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
    print('PASS ROF profiles, concatenated members, embedded sync and truncation')
