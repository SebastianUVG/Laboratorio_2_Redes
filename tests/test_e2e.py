#!/usr/bin/env python3

import json
import os
import subprocess
import sys
import threading
import unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
RECEIVER_ROOT = REPO / "receiver"
sys.path.insert(0, str(RECEIVER_ROOT))

from application import process_line
from transmission import TcpServer

EMISOR = Path(os.environ.get("EMISOR_PATH", REPO / "build-wsl" / "emisor"))


class EndToEndTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not EMISOR.exists():
            raise unittest.SkipTest(f"no se encontró el emisor en {EMISOR}")
        cls.results = []
        cls.lock = threading.Lock()
        cls.received = threading.Event()

        def on_line(raw: str) -> None:
            result = process_line(raw)
            with cls.lock:
                cls.results.append(result)
                cls.received.set()

        cls.server = TcpServer("127.0.0.1", 0, on_line)
        cls.server.start_background()

    @classmethod
    def tearDownClass(cls):
        cls.server.stop()

    def _send(self, extra_args):
        with self.lock:
            self.results.clear()
        self.received.clear()
        command = [
            str(EMISOR),
            "--message",
            "Hola",
            "--host",
            "127.0.0.1",
            "--port",
            str(self.server.port),
            "--metrics-json",
            *extra_args,
        ]
        completed = subprocess.run(command, capture_output=True, text=True, check=False)
        self.assertEqual(completed.returncode, 0, completed.stderr)
        self.assertTrue(self.received.wait(5), "el receptor no obtuvo el paquete")
        with self.lock:
            return json.loads(completed.stdout.strip().splitlines()[-1]), self.results[-1]

    def test_hamming_without_noise(self):
        sender, receiver = self._send(["--algorithm", "H", "--error-probability", "0", "--seed", "1"])
        self.assertEqual(sender["bitsChanged"], 0)
        self.assertTrue(receiver.valid)
        self.assertFalse(receiver.error_detected)
        self.assertEqual(receiver.decoded_message, "Hola")

    def test_hamming_single_bit_correction(self):
        sender, receiver = self._send(["--algorithm", "H", "--flip-bit", "3"])
        self.assertEqual(sender["bitsChanged"], 1)
        self.assertTrue(receiver.error_detected)
        self.assertTrue(receiver.corrected)
        self.assertTrue(receiver.valid)
        self.assertEqual(receiver.decoded_message, "Hola")

    def test_hamming_multiple_errors_observed(self):
        sender, receiver = self._send(["--algorithm", "H", "--error-probability", "1", "--seed", "9"])
        self.assertGreater(sender["bitsChanged"], 1)
        self.assertIsInstance(receiver.valid, bool)

    def test_fletcher8_without_noise(self):
        _, receiver = self._send(["--algorithm", "F8", "--error-probability", "0", "--seed", "1"])
        self.assertTrue(receiver.valid)
        self.assertEqual(receiver.decoded_message, "Hola")

    def test_fletcher8_detects_one_bit(self):
        sender, receiver = self._send(["--algorithm", "F8", "--flip-bit", "0"])
        self.assertEqual(sender["bitsChanged"], 1)
        self.assertTrue(receiver.error_detected)
        self.assertFalse(receiver.corrected)
        self.assertFalse(receiver.valid)
        self.assertIsNone(receiver.decoded_message)

    def test_fletcher16_without_noise_and_one_bit(self):
        _, clean = self._send(["--algorithm", "F16", "--error-probability", "0"])
        self.assertEqual(clean.decoded_message, "Hola")
        _, corrupted = self._send(["--algorithm", "F16", "--flip-bit", "1"])
        self.assertFalse(corrupted.valid)

    def test_fletcher32_without_noise_and_one_bit(self):
        _, clean = self._send(["--algorithm", "F32", "--error-probability", "0"])
        self.assertEqual(clean.decoded_message, "Hola")
        _, corrupted = self._send(["--algorithm", "F32", "--flip-bit", "2"])
        self.assertFalse(corrupted.valid)


if __name__ == "__main__":
    unittest.main()
