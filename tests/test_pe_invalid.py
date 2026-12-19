"""無需外部 PE 檔的錯誤處理測試。"""
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "tools"))
from inspect_pe import inspect


class InvalidPE(unittest.TestCase):
    def test_bad_headers(self):
        for data in (b"", b"M", b"ELF", b"MZ", b"MZ" + bytes(62),
                     b"MZ" + bytes(58) + bytes([255]) * 4):
            with self.subTest(size=len(data)):
                with self.assertRaises(ValueError):
                    inspect(data)

    def test_cli_error(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "無效 資料.bin"
            for content in (None, b"invalid"):
                if content:
                    path.write_bytes(content)
                result = subprocess.run([sys.executable, "-B", str(root / "tools/inspect_pe.py"),
                                         str(path)], capture_output=True, timeout=10)
                self.assertEqual(result.returncode, 2)
                self.assertFalse(result.stdout)
                self.assertTrue(result.stderr)
                if content:
                    self.assertEqual(content, path.read_bytes())
                else:
                    self.assertFalse(path.exists())


if __name__ == "__main__":
    unittest.main()
