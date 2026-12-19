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

    def test_boot(self):
        # --boot enters the boot file in LSN 0 like os9gen -e: DD_BT = its file descriptor,
        # DD_BSZ = 0. Following the segment list of that descriptor gives the file again.
        with tempfile.TemporaryDirectory() as tmp:
            tree = Path(tmp) / 'tree'
            (tree / 'CMDS').mkdir(parents=True)
            for i in range(5): (tree / 'CMDS' / f'c{i}').write_bytes(bytes([i]) * 900)
            boot = bytes((i * 7) & 255 for i in range(70000))   # 137 sectors of 512
            (tree / 'OS9Boot').write_bytes(boot)
            image = Path(tmp) / 'disk.img'
            run('create', image, '--format', 'os9-68k', '--sector-size', '512', '--size', '2M',
                '--tree', tree, '--boot', 'OS9Boot')
            data = image.read_bytes()
            fd_lsn = int.from_bytes(data[0x15:0x18], 'big')
            self.assertNotEqual(fd_lsn, 0)
            self.assertEqual(data[0x18:0x1a], bytes(2))                    # DD_BSZ = 0
            fd = data[fd_lsn * 512:(fd_lsn + 1) * 512]
            size = int.from_bytes(fd[9:13], 'big')
            self.assertEqual(size, len(boot))
            loaded, pos = bytearray(), 16
            while len(loaded) < size and pos + 5 <= 512:
                lsn = int.from_bytes(fd[pos:pos + 3], 'big'); count = int.from_bytes(fd[pos + 3:pos + 5], 'big')
                if count == 0: break
                loaded += data[lsn * 512:(lsn + count) * 512]
                pos += 5
            self.assertEqual(bytes(loaded[:size]), boot)
            self.assertEqual(self.check(image)[0], 0)
            bad = subprocess.run([str(TOOL), 'create', str(Path(tmp) / 'x.img'), '--format', 'os9-68k',
                                  '--size', '1M', '--tree', str(tree), '--boot', 'nofile'], capture_output=True)
            self.assertNotEqual(bad.returncode, 0)

    def check(self, image, *extra):
        r = subprocess.run([str(TOOL), 'check', str(image), *extra], capture_output=True, text=True)
        return r.returncode, r.stdout

    def test_check_x86(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp); tree = root / 'tree'
            (tree / 'sub').mkdir(parents=True)
            (tree / 'sub' / 'data').write_bytes(bytes(range(256)) * 8)
            (tree / 'small').write_bytes(b'abc')
            image = root / 'disk.img'
            run('create', image, '--format', 'os9000-x86', '--size', '1M', '--tree', tree)
            self.assertEqual(self.check(image)[0], 0)
            clean = image.read_bytes()
            s = 512
            ident = clean[:s]
            root_fd = struct.unpack_from('<I', ident, 40)[0]
            def fd_of(lsn): return bytearray(clean[lsn * s:(lsn + 1) * s])
            def put(data, lsn, block):
                data[lsn * s:(lsn + 1) * s] = block
            def reparity(fd):
                struct.pack_into('<I', fd, 4, 0)
                p = 0xffffffff
                for w in struct.iter_unpack('<I', fd): p ^= w[0]
                struct.pack_into('<I', fd, 4, p)
            bitmap = 3 * s                          # bitmap data of the tool's layout
            # lost block: marked but unused; --fix frees it
            data = bytearray(clean); data[bitmap + 1000 // 8] |= 0x80 >> 1000 % 8
            image.write_bytes(data)
            code, out = self.check(image)
            self.assertEqual(code, 1); self.assertIn('lost: 1 blocks', out)
            code, out = self.check(image, '--fix')
            self.assertEqual(code, 0); self.assertIn('fixed: 1', out)
            self.assertEqual(image.read_bytes(), clean)
            # used block free in the bitmap; --fix refuses to touch anything
            data = bytearray(clean); data[bitmap + root_fd // 8] &= ~(0x80 >> root_fd % 8)
            data[bitmap + 1000 // 8] |= 0x80 >> 1000 % 8
            image.write_bytes(data)
            code, out = self.check(image, '--fix')
            self.assertEqual(code, 1); self.assertIn(f'block {root_fd} is in use', out)
            self.assertNotIn('fixed', out)
            # parity error
            data = bytearray(clean); data[root_fd * s + 26] ^= 1
            image.write_bytes(data)
            self.assertIn('parity error', self.check(image)[1])
            # wrong link count
            data = bytearray(clean); fd = fd_of(root_fd)
            struct.pack_into('<H', fd, 18, 7); reparity(fd); put(data, root_fd, fd)
            image.write_bytes(data)
            self.assertIn('link count 7', self.check(image)[1])
            # two files share a block
            listing = {}
            fd = fd_of(root_fd)
            start, count = struct.unpack_from('<II', fd, 48)
            dirdata = clean[start * s:(start + count) * s]
            for off in range(0, struct.unpack_from('<I', fd, 20)[0], 64):
                listing[dirdata[off:off + 44].split(b'\0')[0]] = struct.unpack_from('<I', dirdata, off + 60)[0]
            sub = fd_of(listing[b'sub'])
            start, _ = struct.unpack_from('<II', sub, 48)
            subdir = clean[start * s:(start + 1) * s]
            data_fd = [struct.unpack_from('<I', subdir, off + 60)[0] for off in range(0, 192, 64)
                       if subdir[off:off + 4] == b'data'][0]
            small = fd_of(listing[b'small'])
            other = fd_of(data_fd)
            struct.pack_into('<II', small, 48, *struct.unpack_from('<II', other, 48))
            struct.pack_into('<I', small, 8, 0x777); struct.pack_into('<I', small, 20, 3)
            reparity(small)
            data = bytearray(clean); put(data, listing[b'small'], small)
            image.write_bytes(data)
            self.assertIn('used twice', self.check(image)[1])

    def test_check_classic(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp); tree = root / 'tree'
            (tree / 'sub').mkdir(parents=True)
            (tree / 'sub' / 'data').write_bytes(bytes(range(256)) * 8)
            image = root / 'disk.img'
            run('create', image, '--format', 'os9-68k', '--size', '1M', '--tree', tree)
            self.assertEqual(self.check(image)[0], 0)
            clean = image.read_bytes()
            data = bytearray(clean); data[256 + 300 // 8] |= 0x80 >> 300 % 8
            image.write_bytes(data)
            code, out = self.check(image, '--fix')
            self.assertIn('lost: 1 clusters', out); self.assertEqual(code, 0)
            self.assertEqual(image.read_bytes(), clean)
            rootfd = int.from_bytes(clean[8:11], 'big')
            data = bytearray(clean); data[256 + rootfd // 8] &= ~(0x80 >> rootfd % 8)
            image.write_bytes(data)
            code, out = self.check(image)
            self.assertEqual(code, 1); self.assertIn(f'block {rootfd} is in use', out)


if __name__ == '__main__': unittest.main()
