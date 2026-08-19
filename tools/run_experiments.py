#!/usr/bin/env python3

from __future__ import annotations

import argparse
import csv
import json
import subprocess
import sys
import threading
import time
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(REPO / "receiver"))

from application import process_line, result_to_json
from transmission import TcpServer

ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"
ALGORITHMS = ("H", "F8", "F16", "F32")
LENGTHS = (1, 2, 4, 8, 16, 32, 64, 128, 256)
PROBABILITIES = (0.0, 0.001, 0.005, 0.01, 0.02, 0.05, 0.10)
CSV_FIELDS = [
    "trial",
    "seed",
    "algorithm",
    "messageChars",
    "dataBits",
    "paddingBits",
    "integrityBits",
    "frameBits",
    "overheadBits",
    "overheadRatio",
    "errorProbability",
    "bitsChanged",
    "errorDetected",
    "corrected",
    "receiverAccepted",
    "messageRecoveredExactly",
    "undetectedCorruption",
]


def make_message(length: int) -> str:
    return "".join(ALPHABET[index % len(ALPHABET)] for index in range(length))


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Experimentos emisor C++ ↔ receptor Python")
    parser.add_argument("--emisor", default=str(REPO / "build-wsl" / "emisor"))
    parser.add_argument("--output", default=str(REPO / "results" / "experiment_results.csv"))
    parser.add_argument("--log-jsonl", default=str(REPO / "results" / "receiver.jsonl"))
    parser.add_argument("--repeats", type=int, default=100)
    parser.add_argument("--quick", action="store_true")
    return parser.parse_args()


def wait_for_count(lock: threading.Lock, records: list, expected: int, timeout: float) -> None:
    deadline = time.time() + timeout
    while time.time() < deadline:
        with lock:
            if len(records) >= expected:
                return
        time.sleep(0.01)
    with lock:
        got = len(records)
    raise TimeoutError(f"el receptor solo registró {got} de {expected} paquetes")


def main() -> int:
    args = parse_args()
    emisor = Path(args.emisor)
    if not emisor.exists():
        print(f"Error: no se encontró el emisor en {emisor}", file=sys.stderr)
        return 1
    if args.repeats < 1:
        print("Error: --repeats debe ser mayor que cero", file=sys.stderr)
        return 1

    lengths = (1, 8, 32) if args.quick else LENGTHS
    probabilities = (0.0, 0.01, 0.10) if args.quick else PROBABILITIES
    repeats = 10 if args.quick else args.repeats

    output = Path(args.output)
    log_path = Path(args.log_jsonl)
    output.parent.mkdir(parents=True, exist_ok=True)
    log_path.parent.mkdir(parents=True, exist_ok=True)

    lock = threading.Lock()
    records: list[dict] = []

    def on_line(raw: str) -> None:
        try:
            record = result_to_json(process_line(raw))
        except ValueError as error:
            record = {
                "algorithm": None,
                "dataBits": None,
                "frameBits": None,
                "errorDetected": True,
                "corrected": False,
                "valid": False,
                "decodedMessage": None,
                "parseError": str(error),
            }
        with lock:
            records.append(record)

    server = TcpServer("127.0.0.1", 0, on_line, quiet=True)
    server.start_background()
    log_file = log_path.open("w", encoding="utf-8")
    csv_file = output.open("w", encoding="utf-8", newline="")
    try:
        writer = csv.DictWriter(csv_file, fieldnames=CSV_FIELDS)
        writer.writeheader()
        combo_index = 0
        total_combos = len(ALGORITHMS) * len(lengths) * len(probabilities)
        print(
            f"Experimentos: {total_combos} combinaciones × {repeats} repeticiones "
            f"en 127.0.0.1:{server.port}"
        )
        for algorithm in ALGORITHMS:
            for length in lengths:
                message = make_message(length)
                for probability in probabilities:
                    base_seed = 1_000_000 + combo_index * repeats
                    combo_index += 1
                    with lock:
                        start = len(records)
                    command = [
                        str(emisor),
                        "--message",
                        message,
                        "--algorithm",
                        algorithm,
                        "--error-probability",
                        str(probability),
                        "--host",
                        "127.0.0.1",
                        "--port",
                        str(server.port),
                        "--seed",
                        str(base_seed),
                        "--repeat",
                        str(repeats),
                        "--metrics-json",
                    ]
                    completed = subprocess.run(command, capture_output=True, text=True, check=False)
                    if completed.returncode != 0:
                        print(completed.stderr, file=sys.stderr)
                        raise RuntimeError(f"el emisor falló en {algorithm} L={length} p={probability}")
                    sender_lines = [
                        json.loads(line)
                        for line in completed.stdout.splitlines()
                        if line.startswith("{")
                    ]
                    if len(sender_lines) != repeats:
                        raise RuntimeError("el emisor no devolvió una línea JSON por repetición")
                    wait_for_count(lock, records, start + repeats, timeout=30)
                    with lock:
                        batch = records[start:start + repeats]
                    for trial, (sender, receiver) in enumerate(zip(sender_lines, batch)):
                        accepted = bool(receiver.get("valid"))
                        decoded = receiver.get("decodedMessage")
                        recovered = accepted and decoded == message
                        undetected = accepted and not recovered
                        row = {
                            "trial": trial,
                            "seed": sender.get("seed"),
                            "algorithm": algorithm,
                            "messageChars": length,
                            "dataBits": sender["dataBits"],
                            "paddingBits": sender["paddingBits"],
                            "integrityBits": sender["integrityBits"],
                            "frameBits": sender["transmittedBits"],
                            "overheadBits": sender["overheadBits"],
                            "overheadRatio": sender["overheadRatio"],
                            "errorProbability": probability,
                            "bitsChanged": sender["bitsChanged"],
                            "errorDetected": receiver.get("errorDetected"),
                            "corrected": receiver.get("corrected"),
                            "receiverAccepted": accepted,
                            "messageRecoveredExactly": recovered,
                            "undetectedCorruption": undetected,
                        }
                        writer.writerow(row)
                        log_file.write(json.dumps(receiver, ensure_ascii=True) + "\n")
                    csv_file.flush()
                    log_file.flush()
                    print(
                        f"[{combo_index}/{total_combos}] {algorithm} L={length} p={probability} listo"
                    )
        print(f"CSV escrito en {output}")
        return 0
    finally:
        server.stop()
        log_file.close()
        csv_file.close()


if __name__ == "__main__":
    raise SystemExit(main())
