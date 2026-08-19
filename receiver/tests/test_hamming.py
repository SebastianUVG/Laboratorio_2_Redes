import json
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from link.hamming import decode, extract_data, syndrome

VECTORS = Path(__file__).resolve().parents[2] / "tests" / "vectors.json"


def flip_bit(frame: str, index: int) -> str:
    bits = list(frame)
    bits[index] = "1" if bits[index] == "0" else "0"
    return "".join(bits)


class HammingTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with VECTORS.open(encoding="utf-8") as handle:
            vectors = json.load(handle)["hamming"]
        cls.nibble = next(item for item in vectors if item["data"] == "1011")
        cls.letter_a = next(item for item in vectors if item.get("message") == "A")

    def test_frame_without_error(self):
        result = decode(self.letter_a["frame"], 8)
        self.assertFalse(result.error_detected)
        self.assertFalse(result.corrected)
        self.assertTrue(result.valid)
        self.assertEqual(result.data_bits, self.letter_a["bits"])
        self.assertEqual(syndrome(self.letter_a["frame"]), 0)
        self.assertEqual(extract_data(self.nibble["frame"]), self.nibble["data"])

    def test_single_bit_errors_on_a(self):
        frame = self.letter_a["frame"]
        for index in range(len(frame)):
            with self.subTest(index=index):
                result = decode(flip_bit(frame, index), 8)
                self.assertTrue(result.error_detected)
                self.assertTrue(result.corrected)
                self.assertTrue(result.valid)
                self.assertEqual(result.data_bits, self.letter_a["bits"])

    def test_single_bit_errors_on_nibble(self):
        frame = self.nibble["frame"]
        for index in range(len(frame)):
            with self.subTest(index=index):
                result = decode(flip_bit(frame, index), 4)
                self.assertTrue(result.valid)
                self.assertEqual(result.data_bits, self.nibble["data"])

    def test_unprocessable_syndrome_outside_frame(self):
        # Errores en posiciones 7 y 8 producen síndrome 15, fuera de la trama de 12 bits.
        corrupted = flip_bit(flip_bit(self.letter_a["frame"], 6), 7)
        result = decode(corrupted, 8)
        self.assertTrue(result.error_detected)
        self.assertFalse(result.corrected)
        self.assertFalse(result.valid)
        self.assertIsNone(result.data_bits)

    def test_invalid_structure(self):
        result = decode("", 8)
        self.assertFalse(result.valid)
        result = decode("02", 1)
        self.assertFalse(result.valid)


if __name__ == "__main__":
    unittest.main()
