#!/usr/bin/env python3
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import unittest

TOOL = Path(__file__).with_name('fat')


def run(*args, check=True):
    return subprocess.run([str(TOOL), *map(str, args)], check=check, capture_output=True, text=True)


def tree(root):
    (root / 'CMDS').mkdir(parents=True)
    (root / 'SYS' / 'MAN').mkdir(parents=True)
    (root / 'Long Directory Name').mkdir()
    (root / 'empty').write_bytes(b'')
    (root / 'q9boot').write_bytes(bytes(range(256)) * 1300)            # several clusters
    (root / 'q9pi400.img').write_bytes(b'\x5f\x20\x03\xd5' * 100)
    (root / 'MixedCase.Txt').write_text('mixed')
    (root / 'Long Directory Name' / 'a rather long file name.bin').write_bytes(os.urandom(70000))
    for i in range(150):                                               # directory over a cluster
        (root / 'CMDS' / f'command_with_long_name_{i:03}').write_text(str(i))
    (root / 'SYS' / 'MAN' / 'cat.1').write_text('cat')


class FatTest(unittest.TestCase):
    def test_roundtrip(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            tree(tmp / 'tree')
            image = tmp / 'sd.img'
            run('create', image, '--size', '64M', '--label', 'Q9PI400', '--tree', tmp / 'tree')
            listing = run('list', image).stdout
            self.assertIn('Long Directory Name/a rather long file name.bin', listing)
            self.assertIn('CMDS/command_with_long_name_149', listing)
            run('extract', image, tmp / 'out')
            for path in (tmp / 'tree').rglob('*'):
                other = tmp / 'out' / path.relative_to(tmp / 'tree')
                if path.is_dir():
                    self.assertTrue(other.is_dir(), other)
                else:
                    self.assertEqual(path.read_bytes(), other.read_bytes(), path)
            self.assertEqual(len(list((tmp / 'tree').rglob('*'))), len(list((tmp / 'out').rglob('*'))))

    def test_layout(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            image = tmp / 'sd.img'
            run('create', image, '--size', '64M')
            data = image.read_bytes()[:4096 * 512]
            self.assertEqual(len(image.read_bytes()), 64 << 20)
            self.assertEqual(data[510:512], b'\x55\xaa')
            self.assertEqual(data[446 + 4], 0x0c)                      # FAT32 LBA
            start, count = struct.unpack_from('<II', data, 446 + 8)
            self.assertEqual((start, count), (2048, (64 << 11) - 2048))
            bs = data[start * 512:(start + 1) * 512]
            self.assertEqual(bs[82:90], b'FAT32   ')
            self.assertEqual(bs[510:512], b'\x55\xaa')
            self.assertEqual(struct.unpack_from('<H', bs, 11)[0], 512)
            self.assertEqual(struct.unpack_from('<I', bs, 44)[0], 2)   # root cluster
            fsinfo = data[(start + 1) * 512:(start + 2) * 512]
            self.assertEqual(fsinfo[:4], b'RRaA')
            self.assertEqual(bs, data[(start + 6) * 512:(start + 7) * 512])   # backup

    def test_mtools(self):
        if not shutil.which('mdir'):
            self.skipTest('mtools not installed')
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            tree(tmp / 'tree')
            image = tmp / 'sd.img'
            run('create', image, '--size', '64M', '--label', 'Q9PI400', '--tree', tmp / 'tree')
            out = subprocess.run(['mdir', '-i', f'{image}@@1M', '::'], check=True,
                                 capture_output=True, text=True).stdout
            self.assertIn('Q9PI400', out)
            self.assertIn('MixedCase.Txt', out)
            data = subprocess.run(['mtype', '-i', f'{image}@@1M',
                                   '::/Long Directory Name/a rather long file name.bin'],
                                  check=True, capture_output=True).stdout
            self.assertEqual(data, (tmp / 'tree' / 'Long Directory Name' /
                                    'a rather long file name.bin').read_bytes())

    def test_refusals(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            (tmp / 'tree').mkdir()
            (tmp / 'tree' / 'link').symlink_to('nowhere')
            self.assertEqual(run('create', tmp / 'a.img', '--size', '64M', '--tree', tmp / 'tree',
                                 check=False).returncode, 1)
            self.assertFalse((tmp / 'a.img').exists())
            self.assertEqual(run('create', tmp / 'b.img', '--size', '8M', check=False).returncode, 1)
            run('create', tmp / 'c.img', '--size', '64M')
            self.assertEqual(run('create', tmp / 'c.img', '--size', '64M',
                                 check=False).returncode, 1)          # image must be new
            note = run('create', tmp / 'd.img', '--size', '64M').stderr
            self.assertIn('SDHC', note)


if __name__ == '__main__':
    unittest.main()
