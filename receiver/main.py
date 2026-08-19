#!/usr/bin/env python3

from pathlib import Path
import argparse
import sys

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT))

from application import handle_line
from transmission import TcpServer


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Receptor TCP del Laboratorio 2")
    parser.add_argument("--host", default="0.0.0.0")
    parser.add_argument("--port", type=int, default=5000)
    parser.add_argument("--log-jsonl", default=None)
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    if not 1 <= args.port <= 65535:
        print("Error: el puerto debe estar entre 1 y 65535", file=sys.stderr)
        return 1

    log_file = None
    try:
        if args.log_jsonl:
            log_path = Path(args.log_jsonl)
            log_path.parent.mkdir(parents=True, exist_ok=True)
            log_file = log_path.open("a", encoding="utf-8")

        def on_line(raw: str) -> None:
            handle_line(raw, log_file)

        server = TcpServer(args.host, args.port, on_line)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            print("\nReceptor detenido.")
        finally:
            server.stop()
        return 0
    except Exception as error:
        print(f"Error: {error}", file=sys.stderr)
        return 1
    finally:
        if log_file is not None:
            log_file.close()


if __name__ == "__main__":
    raise SystemExit(main())
