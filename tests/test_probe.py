"""MIT. Independent hashes and synthetic process-memory tests."""
import hashlib
import os
from pathlib import Path
import subprocess
import unittest

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / 'build' / ('probe-tests.exe' if os.name == 'nt' else 'probe-tests')

class ProbeTests(unittest.TestCase):
    def test_synthetic_memory(self):
        subprocess.run([EXE], check=True, capture_output=True)

    def test_sha256_against_hashlib(self):
        for size in [0, 1, 3, 55, 56, 63, 64, 65, 119, 120, 127, 128, 129, 4096, 1000000]:
            with self.subTest(size=size):
                expected = hashlib.sha256(bytes((i*37+11)&255 for i in range(size))).hexdigest()
                actual = subprocess.check_output([EXE, '--sha-pattern', str(size)], text=True).strip()
                self.assertEqual(actual, expected)
