import json
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from presentation import decode_ascii, encode_ascii

VECTORS = Path(__file__).resolve().parents[2] / "tests" / "vectors.json"


class PresentationTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with VECTORS.open(encoding="utf-8") as handle:
            cls.vectors = json.load(handle)["ascii"]

    def test_known_vectors(self):
        for vector in self.vectors:
            with self.subTest(message=vector["message"]):
                self.assertEqual(encode_ascii(vector["message"]), vector["bits"])
                self.assertEqual(decode_ascii(vector["bits"]), vector["message"])

    def test_roundtrip_hola(self):
        self.assertEqual(decode_ascii(encode_ascii("Hola")), "Hola")

    def test_invalid_length(self):
        with self.assertRaises(ValueError):
            decode_ascii("0100000")

    def test_invalid_bits(self):
        with self.assertRaises(ValueError):
            decode_ascii("0100000x")

    def test_empty(self):
        with self.assertRaises(ValueError):
            decode_ascii("")
        with self.assertRaises(ValueError):
            encode_ascii("")


if __name__ == "__main__":
    unittest.main()
