"""MIT. Synthetic ELF fixtures only; no game bytes, keys or inferred hooks."""
import hashlib
import importlib.util
import json
from pathlib import Path
import struct
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('inspect_game', ROOT / 'tools/inspect_game.py')
probe = importlib.util.module_from_spec(spec)
spec.loader.exec_module(probe)


def fake_elf():
    data = bytearray(1024)
    data[:7] = b'\x7fELF\x02\x01\x01'
    struct.pack_into('<HHIQQQIHHHHHH', data, 16, 3, 62, 1, 0, 64, 0, 0, 64, 56, 1, 0, 0, 0)
    struct.pack_into('<IIQQQQQQ', data, 64, 1, 5, 256, 4096, 4096, 768, 768, 1)
    for offset, text in ((300, b'FRONTEND'), (400, 'pause_menu'.encode('utf-16-le')),
                         (500, 'catalogue'.encode('utf-16-be'))):
        data[offset:offset+len(text)] = text
    return bytes(data)


class InspectGameTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name) / 'game'
        (self.root / 'sce_sys').mkdir(parents=True)
        self.param = self.root / 'sce_sys/param.json'
        self.param.write_text(json.dumps({'titleId': 'PPSA38500', 'contentVersion': '01.002.001'}))
        self.elf = self.root / 'eboot.bin'
        self.elf.write_bytes(fake_elf())

    def tearDown(self):
        self.temp.cleanup()

    def test_read_only_identity_segments_and_fixed_markers(self):
        original = self.elf.read_bytes()
        report = probe.inspect(self.root)
        self.assertEqual(report['executable_sha256'], hashlib.sha256(original).hexdigest())
        self.assertEqual(report['markers']['frontend']['count'], 1)
        # A zero-padded UTF-16 string can match the opposite endian encoding one
        # byte away too. Preserve the ambiguity instead of guessing an address.
        self.assertEqual(report['markers']['pause_menu']['count'], 2)
        self.assertEqual(report['markers']['catalogue']['count'], 2)
        self.assertIn({'file_offset': 400, 'virtual_addresses': [4240], 'encoding': 'utf-16-le'},
                      report['markers']['pause_menu']['locations'])
        self.assertIn({'file_offset': 500, 'virtual_addresses': [4340], 'encoding': 'utf-16-be'},
                      report['markers']['catalogue']['locations'])
        self.assertEqual(report['markers']['frontend']['locations'][0]['virtual_addresses'], [4140])
        self.assertFalse(report['store_entrypoint_identified'])
        self.assertFalse(report['identity']['running_build_verified'])
        self.assertEqual(self.elf.read_bytes(), original)
        self.assertNotIn(str(self.root), json.dumps(report))

    def test_wrong_version_rejected(self):
        self.param.write_text('{"titleId":"PPSA38500","contentVersion":"01.002.002"}')
        with self.assertRaises(probe.InspectionError): probe.inspect(self.root)

    def test_duplicate_or_missing_metadata_rejected(self):
        for data in ['{}', '[]', '{"titleId":"PPSA38500","titleId":"PPSA38500"}']:
            self.param.write_text(data)
            with self.assertRaises(probe.InspectionError): probe.inspect(self.root)

    def test_non_elf_and_broken_program_headers_rejected(self):
        original = fake_elf()
        for replacement in (b'not an ELF'+bytes(1024), original[:100]):
            self.elf.write_bytes(replacement)
            with self.assertRaises(probe.InspectionError): probe.inspect(self.root)
        bad = bytearray(original)
        struct.pack_into('<Q', bad, 64+32, 2**40)
        self.elf.write_bytes(bad)
        with self.assertRaises(probe.InspectionError): probe.inspect(self.root)

    def test_input_folder_and_existing_outputs_cannot_be_overwritten(self):
        report = probe.inspect(self.root)
        with self.assertRaises(probe.InspectionError):
            probe.write_report(report, self.root / 'report.json', self.root, self.elf)
        output = Path(self.temp.name) / 'report.json'
        probe.write_report(report, output, self.root, self.elf)
        with self.assertRaises(FileExistsError):
            probe.write_report(report, output, self.root, self.elf)

    def test_marker_output_is_bounded(self):
        data = fake_elf() + b' frontend ' * 100
        self.elf.write_bytes(data)
        report = probe.inspect(self.root)
        self.assertEqual(report['markers']['frontend']['count'], 101)
        self.assertEqual(len(report['markers']['frontend']['locations']), 32)
        self.assertTrue(report['markers']['frontend']['truncated'])


if __name__ == '__main__':
    unittest.main()
