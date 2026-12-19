"""使用只有 ACPI 共用標頭的合成資料，並非有效的 WPBT payload。"""
import sys
import unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from check_wpbt_header import inspect_header


def header():
    data = bytearray(36)
    data[:4] = b"WPBT"
    data[4:8] = len(data).to_bytes(4, "little")
    data[8] = 1
    data[9] = (-sum(data)) & 255
    return data


class TestHeader(unittest.TestCase):
    def test_valid_common_header(self):
        result = inspect_header(header())
        self.assertEqual(result["status"], "ACPI_HEADER_VALID")
        self.assertFalse(result["wpbt_payload_validated"])

    def test_invalid(self):
        good = header()
        bad_sum = good.copy()
        bad_sum[9] ^= 1
        bad_sig = good.copy()
        bad_sig[0] = 0
        bad_len = good.copy()
        bad_len[4] = 255
        for test in (b"", good[:35], bad_sum, bad_sig, bad_len, good + b"x"):
            with self.subTest(data=test):
                with self.assertRaises(ValueError):
                    inspect_header(test)


if __name__ == "__main__":
    unittest.main()
