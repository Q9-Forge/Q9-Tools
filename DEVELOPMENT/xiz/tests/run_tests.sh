#!/bin/bash
#--------------------------------------------------------------------------------------------------
# File:        run_tests.sh
#
# Description: Tests for xiz. Builds archives from generated data (LZW with 16 bits and table
#              clears, LZW with flag byte 0 and 13 bits, deflate with fixed, dynamic and stored
#              blocks, unpacked entries, folders) and checks listing, testing and unpacking,
#              plus a wrong checksum, an unsafe name, an existing file and a cut archive.
# Owner:       afoe / ada
# Version:     0.10
#
# This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
#
# Edition History
#---------+-----+--------------------------------------------------------------------------+------
# Date    | Ver.| Description                                                              | By
#---------+-----+--------------------------------------------------------------------------+------
# 26-12-02| 0.10| Initial version                                                          | ada
#---------+-----+--------------------------------------------------------------------------+------
#
# Usage: tests/run_tests.sh [<xiz binary>]   (without argument xiz.c is built with cc)
# Needs: cc, python3, compress. Exit status: number of failed checks.

set -u
here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d "${TMPDIR:-/tmp}/xiz_test.XXXXXX")
trap 'rm -rf "$work"' EXIT
fails=0

pass() { echo "PASS $1"; }
fail() { echo "FAIL $1"; fails=$((fails + 1)); }

xiz=${1:-}
if [ -z "$xiz" ]; then
    xiz="$work/xiz"
    cc -std=c11 -pedantic -O2 -Wall -Wextra -Werror -o "$xiz" "$here/../xiz.c" || exit 1
fi

# Test data and archives, written by python3 into $work.
python3 -I - "$work" <<'EOF'
import os, random, struct, subprocess, sys, zlib

work = sys.argv[1]
rnd = random.Random(9)
words = [''.join(rnd.choice('abcdefghijklmnopqrstuvwxyz') for _ in range(rnd.randint(2, 9)))
         for _ in range(4000)]

def text(n):
    out = []
    size = 0
    while size < n:
        w = rnd.choice(words) + rnd.choice([' ', ' ', ' ', '\n', ', '])
        out.append(w)
        size += len(w)
    return ''.join(out).encode()[:n]

data = {
    'big.bin':    bytes(rnd.getrandbits(8) for _ in range(250000)) + text(250000),
    'old.bin':    text(120000),
    'dynamic.txt': text(30000),
    'fixed.txt':  text(3000),
    'stored.bin': bytes(rnd.getrandbits(8) for _ in range(70000)),
    'raw.bin':    bytes(range(256)) * 4,
    'empty.bin':  b'',
}
for name, blob in data.items():
    open(os.path.join(work, name), 'wb').write(blob)

def lzw(name, bits, zero_flag=False):
    out = subprocess.run(['compress', '-c', '-b', str(bits), os.path.join(work, name)],
                         capture_output=True).stdout
    if zero_flag:
        out = out[:2] + b'\0' + out[3:]
    return out

def gz(blob, level=9, strategy=zlib.Z_DEFAULT_STRATEGY):
    c = zlib.compressobj(level, zlib.DEFLATED, -15, 9, strategy)
    raw = c.compress(blob) + c.flush()
    return (b'\x1f\x8b\x08\x00\0\0\0\0\0\x03' + raw +
            struct.pack('<II', zlib.crc32(blob), len(blob) & 0xFFFFFFFF))

# entries: (name, unpacked data, packed data) or (folder name, None, None)
entries = [
    ('dynamic.txt', data['dynamic.txt'], gz(data['dynamic.txt'])),
    ('raw.bin', data['raw.bin'], data['raw.bin']),
    ('DE', None, None),
    ('big.bin', data['big.bin'], lzw('big.bin', 16)),
    ('old.bin', data['old.bin'], lzw('old.bin', 13, zero_flag=True)),
    ('EN', None, None),
    ('fixed.txt', data['fixed.txt'], gz(data['fixed.txt'], strategy=zlib.Z_FIXED)),
    ('stored.bin', data['stored.bin'], gz(data['stored.bin'], level=0)),
    ('empty.bin', b'', b''),
]

def archive(path, ents):
    dirpart = b''
    body = b''
    for name, blob, packed in ents:
        if blob is None:
            dirpart += name.encode() + b'\0' + struct.pack('<6I', 0, 0x40000, 0, 0, 1, 0)
        else:
            dirpart += name.encode() + b'\0' + struct.pack('<6I', len(blob), 0x600,
                                                            2026 << 16 | 12 << 8 | 2,
                                                            1 << 8 | 23, 0, len(packed))
            body += packed
    hdr = struct.pack('<4I', 1, len(ents), 64, len(dirpart))
    hdr += b'Q9-Forge test'.ljust(32) + b'2026/12/02 01:23'
    open(path, 'wb').write(hdr + dirpart + body)

archive(os.path.join(work, 'good.xiz'), entries)

bad = list(entries)
name, blob, packed = bad[0]
bad[0] = (name, blob, packed[:-8] + struct.pack('<I', zlib.crc32(blob) ^ 1) + packed[-4:])
archive(os.path.join(work, 'badsum.xiz'), bad)

archive(os.path.join(work, 'unsafe.xiz'), [('../evil.txt', b'x', b'x'), ('ok.txt', b'y', b'y')])

good = open(os.path.join(work, 'good.xiz'), 'rb').read()
open(os.path.join(work, 'cut.xiz'), 'wb').write(good[:len(good) // 2])
EOF
[ -f "$work/good.xiz" ] || { echo "FAIL could not build the test archives"; exit 1; }

# 1. listing shows every entry with folder and method
out=$("$xiz" -l "$work/good.xiz")
if [ $? -eq 0 ] && echo "$out" | grep -q "lzw .*DE/big.bin" && echo "$out" | grep -q "lzw .*DE/old.bin" \
   && echo "$out" | grep -q "deflate .*EN/fixed.txt" && echo "$out" | grep -q "stored .*raw.bin" \
   && echo "$out" | grep -q "2026-12-02  01:23"; then
    pass "list"
else
    fail "list"; echo "$out"
fi

# 2. test: all files fine
out=$("$xiz" -t "$work/good.xiz")
if [ $? -eq 0 ] && echo "$out" | grep -q "7 files ok, 0 with a wrong checksum, 0 failed"; then
    pass "test"
else
    fail "test"; echo "$out"
fi

# 3. unpack and compare every file
"$xiz" -x -d="$work/out/sub" "$work/good.xiz" > /dev/null
rc=$?
ok=1
for f in dynamic.txt raw.bin DE/big.bin DE/old.bin EN/fixed.txt EN/stored.bin EN/empty.bin; do
    cmp -s "$work/out/sub/$f" "$work/$(basename "$f")" || { ok=0; echo "  differs: $f"; }
done
if [ $rc -eq 0 ] && [ $ok -eq 1 ]; then pass "unpack"; else fail "unpack"; fi

# 4. existing files are kept without -o and replaced with -o
"$xiz" -x -d="$work/out/sub" "$work/good.xiz" > /dev/null 2>&1
rc1=$?
"$xiz" -x -o -d="$work/out/sub" "$work/good.xiz" > /dev/null 2>&1
rc2=$?
if [ $rc1 -ne 0 ] && [ $rc2 -eq 0 ]; then pass "overwrite"; else fail "overwrite ($rc1/$rc2)"; fi

# 5. wrong checksum is reported
out=$("$xiz" -t "$work/badsum.xiz")
if [ $? -ne 0 ] && echo "$out" | grep -q "checksum wrong  dynamic.txt"; then
    pass "wrong checksum"
else
    fail "wrong checksum"; echo "$out"
fi

# 6. unsafe names are not written
mkdir -p "$work/jail/in"
"$xiz" -x -d="$work/jail/in" "$work/unsafe.xiz" > /dev/null 2>&1
rc=$?
if [ $rc -ne 0 ] && [ ! -e "$work/jail/evil.txt" ] && [ -f "$work/jail/in/ok.txt" ]; then
    pass "unsafe name"
else
    fail "unsafe name"
fi

# 7. a cut archive is rejected without a crash
"$xiz" -t "$work/cut.xiz" > /dev/null 2>&1
rc=$?
if [ $rc -eq 1 ]; then pass "cut archive"; else fail "cut archive (rc $rc)"; fi

# 8. wrong call
"$xiz" -q "$work/good.xiz" > /dev/null 2>&1
if [ $? -eq 2 ]; then pass "usage"; else fail "usage"; fi

echo "$fails failed"
exit $fails
