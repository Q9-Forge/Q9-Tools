#!/usr/bin/env python3
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest

TOOL = Path(__file__).with_name('rbf')


def run(*args):
    return subprocess.run([str(TOOL), *map(str, args)], check=True, capture_output=True, text=True)


class RbfTest(unittest.TestCase):
    def test_roundtrip_and_x86_metadata(self):
        for fmt in ('os9-68k', 'os9000-x86'):
            with self.subTest(format=fmt), tempfile.TemporaryDirectory() as tmp:
                root = Path(tmp)
                tree = root / 'tree'
                (tree / 'sub').mkdir(parents=True)
                (tree / 'empty').write_bytes(b'')
                (tree / 'sub' / 'data').write_bytes(bytes(range(256)) * 20)
                for i in range(20): (tree / f'f{i:02}').write_text(str(i))
                image = root / 'disk.img'
                run('create', image, '--format', fmt, '--size', '2M', '--tree', tree)
                listing = run('list', image).stdout
                self.assertIn('sub/data', listing)
                out = root / 'out'
                run('extract', image, out)
                for source in tree.rglob('*'):
                    dest = out / source.relative_to(tree)
                    self.assertEqual(source.is_dir(), dest.is_dir())
                    if source.is_file(): self.assertEqual(source.read_bytes(), dest.read_bytes())
                if fmt == 'os9000-x86':
                    with image.open('rb') as f:
                        ident = f.read(512)
                        self.assertEqual(struct.unpack_from('<I', ident)[0], 0xadb0b0ad)
                        self.assertEqual(struct.unpack_from('<H', ident, 20)[0], 512)
                        self.assertEqual(ident[88], ord('L'))
                        for block in (1, 2):
                            f.seek(block * 512)
                            fd = f.read(512)
                            parity = 0
                            for (word,) in struct.iter_unpack('<I', fd): parity ^= word
                            self.assertEqual(parity, 0xffffffff)
                            self.assertEqual(struct.unpack_from('<II', fd, 504), (block, block))
                        f.seek(3 * 512)
                        bitmap = f.read(512)
                        for i in range(4): self.assertTrue(bitmap[i // 8] & (0x80 >> (i % 8)))

    def test_empty_and_no_overwrite(self):
        with tempfile.TemporaryDirectory() as tmp:
            image = Path(tmp) / 'disk.img'
            run('create', image, '--format', 'os9000-x86', '--size', '1M')
            self.assertEqual(run('list', image).stdout, '')
            before = image.read_bytes()
            p = subprocess.run([str(TOOL), 'create', str(image), '--format', 'os9000-x86', '--size', '1M'], capture_output=True)
            self.assertNotEqual(p.returncode, 0)
            self.assertEqual(image.read_bytes(), before)

    def test_place(self):
        with tempfile.TemporaryDirectory() as tmp:
            tree = Path(tmp) / 'tree'
            (tree / 'CMDS').mkdir(parents=True)
            boot = bytes(range(256)) * 9          # 2304 bytes = 5 sectors of 512
            (tree / 'Q9Boot').write_bytes(boot)
            for i in range(30): (tree / 'CMDS' / f'c{i:02}').write_bytes(bytes([i]) * 700)
            image = Path(tmp) / 'disk.img'
            run('create', image, '--format', 'os9-68k', '--sector-size', '512', '--size', '2M',
                '--tree', tree, '--place', 'Q9Boot=16')
            data = image.read_bytes()
            self.assertEqual(data[16 * 512:16 * 512 + len(boot)], boot)   # contiguous at LSN 16
            out = Path(tmp) / 'out'
            run('extract', image, out)                                    # nothing overwrote it
            for source in tree.rglob('*'):
                if source.is_file():
                    self.assertEqual(source.read_bytes(), (out / source.relative_to(tree)).read_bytes())
            bad = subprocess.run([str(TOOL), 'create', str(Path(tmp) / 'x.img'), '--format', 'os9-68k',
                                  '--size', '1M', '--tree', str(tree), '--place', 'nofile=20'], capture_output=True)
            self.assertNotEqual(bad.returncode, 0)

if __name__ == '__main__': unittest.main()
