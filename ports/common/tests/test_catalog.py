"""Check the catalog against the checkout, including nested source directories."""
from copy import deepcopy
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

COMMON = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(COMMON))
import q9_commands as catalog


class CatalogTests(unittest.TestCase):
    def test_selection(self):
        base = catalog.commands(native=False)
        native = catalog.commands(native=True)
        self.assertEqual(native['fbrowse']['source'], 'APPS/fbrowse/fbrowse.c')
        self.assertNotIn('fbrowse', base)
        self.assertEqual({name: entry for name, entry in native.items()
                          if not entry.get('native_only')}, base)
        self.assertTrue({'attr', 'df', 'ps', 'touch', 'who'} <= native.keys() - base.keys())
        self.assertTrue({'devs', 'paths', 'pd'} <= base.keys())
        for selection in (base, native):
            self.assertEqual(selection['alias']['source'], 'SYSTEM/alias/alias.c')
        self.assertEqual(catalog.data_size(base['dir']), 25000)
        self.assertEqual(catalog.data_size(base['debug']), 4096)
        self.assertEqual(catalog.data_size(base['echo']), 512)
        self.assertFalse(any('extra' in entry for entry in native.values()))
        self.assertNotEqual(catalog.warnings(base['iso2kr'], 'clang'),
                            catalog.warnings(base['iso2kr'], 'gcc'))
        self.assertEqual(catalog.programs('shared')['reboot'], catalog.programs('native')['halt'])
        self.assertEqual(catalog.power_operations()['reboot'], 1)

    def test_documentation(self):
        self.assertEqual((COMMON/'COMMANDS.md').read_text(), catalog.documentation())

    def test_duplicate_key(self):
        with self.assertRaisesRegex(ValueError, 'Duplicate catalog key'):
            catalog._unique([('copy', {}), ('copy', {})])

    def test_bad_metadata(self):
        def check(message, change):
            data = {key: deepcopy(catalog._load(key)) for key in ('commands', 'profiles')}
            change(data)
            with patch.object(catalog, '_load', data.__getitem__):
                with self.assertRaisesRegex(ValueError, message):
                    catalog.inventory()
        check('Duplicate command', lambda d: d['profiles']['programs']['power']['operations'].update(
            echo=[99, 'shared']))
        check('Duplicate source ownership', lambda d: d['profiles']['groups'][0]['paths'].append('SYSTEM/dir'))
        check('Missing or invalid', lambda d: d['commands']['dir'].update(source='../missing.c'))
        check('stale', lambda d: d['profiles']['groups'][0]['paths'].append('SYSTEM/nonexistent'))

    def test_nested_assembly(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for area in catalog.AREAS:
                (root/area).mkdir()
            for directory in catalog.inventory():
                (root/directory).symlink_to(catalog.ROOT/directory, target_is_directory=True)
            catalog.inventory(root)
            new = root/'UNIX/new/cpu/start.S'
            new.parent.mkdir(parents=True)
            new.touch()
            with self.assertRaisesRegex(ValueError, 'Unclassified.*UNIX/new'):
                catalog.inventory(root)
