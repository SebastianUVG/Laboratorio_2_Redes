import json
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from protocol import parse_packet

VECTORS = Path(__file__).resolve().parents[2] / "tests" / "vectors.json"


class ProtocolTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with VECTORS.open(encoding="utf-8") as handle:
            cls.vectors = json.load(handle)["protocol"]

    def test_valid_vectors(self):
        for vector in self.vectors:
            with self.subTest(algorithm=vector["algorithm"]):
                packet = parse_packet(vector["packet"])
                self.assertEqual(packet.algorithm, vector["algorithm"])
                self.assertEqual(packet.data_bits, vector["dataBits"])
                self.assertEqual(packet.frame, vector["frame"])
                self.assertEqual(packet.frame_bits, len(vector["frame"]))

    def test_rejects_missing_fields(self):
        with self.assertRaises(ValueError):
            parse_packet("H|8|12\n")

    def test_rejects_extra_fields(self):
        with self.assertRaises(ValueError):
            parse_packet("H|8|12|100010010001|extra\n")

    def test_rejects_unknown_algorithm(self):
        with self.assertRaises(ValueError):
            parse_packet("X|8|12|100010010001\n")

    def test_rejects_length_mismatch(self):
        with self.assertRaises(ValueError):
            parse_packet("H|8|11|100010010001\n")

    def test_rejects_non_binary(self):
        with self.assertRaises(ValueError):
            parse_packet("H|8|12|10001001000x\n")

    def test_rejects_data_bits_not_multiple_of_eight(self):
        with self.assertRaises(ValueError):
            parse_packet("H|7|12|100010010001\n")

    def test_rejects_incompatible_frame_size(self):
        with self.assertRaises(ValueError):
            parse_packet("F8|8|16|0100000101000001\n")


if __name__ == "__main__":
    unittest.main()
