import json
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from link.fletcher import verify
from presentation import encode_ascii

VECTORS = Path(__file__).resolve().parents[2] / "tests" / "vectors.json"


def flip_bit(frame: str, index: int) -> str:
    bits = list(frame)
    bits[index] = "1" if bits[index] == "0" else "0"
    return "".join(bits)


class FletcherTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with VECTORS.open(encoding="utf-8") as handle:
            cls.vectors = json.load(handle)["fletcher"]

    def test_valid_checksums_and_padding(self):
        for vector in self.vectors:
            with self.subTest(algorithm=vector["algorithm"], message=vector["message"]):
                result = verify(vector["frame"], vector["dataBits"], vector["algorithm"])
                self.assertFalse(result.error_detected)
                self.assertFalse(result.corrected)
                self.assertTrue(result.valid)
                self.assertEqual(len(result.data_bits), vector["dataBits"])
                self.assertEqual(result.data_bits, encode_ascii(vector["message"]))
                checksum_bits = vector["integrityBits"]
                padded = vector["frame"][:-checksum_bits]
                self.assertEqual(len(padded) - vector["dataBits"], vector["paddingBits"])

    def test_detects_data_padding_and_checksum_flips(self):
        cases = [
            ("F8", "A", 0),
            ("F16", "A", 8),
            ("F32", "A", -1),
        ]
        by_key = {(item["algorithm"], item["message"]): item for item in self.vectors}
        for algorithm, message, index in cases:
            vector = by_key[(algorithm, message)]
            frame = vector["frame"]
            if index < 0:
                index = len(frame) + index
            result = verify(flip_bit(frame, index), vector["dataBits"], algorithm)
            self.assertTrue(result.error_detected)
            self.assertFalse(result.corrected)
            self.assertFalse(result.valid)
            self.assertIsNone(result.data_bits)

    def test_invalid_frame(self):
        result = verify("01", 8, "F8")
        self.assertFalse(result.valid)
        result = verify("0" * 24, 32, "F8")
        self.assertFalse(result.valid)


if __name__ == "__main__":
    unittest.main()
