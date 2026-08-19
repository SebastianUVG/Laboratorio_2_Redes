"""Receptor TCP mínimo para inspeccionar el paquete crudo. No es el receptor del laboratorio."""

import socket
import sys


def parse_port() -> int:
    if len(sys.argv) > 2:
        raise ValueError("Uso: python tools/test_receiver.py [puerto]")
    port = int(sys.argv[1]) if len(sys.argv) == 2 else 5000
    if not 1 <= port <= 65535:
        raise ValueError("El puerto debe estar entre 1 y 65535")
    return port


def main() -> int:
    try:
        port = parse_port()
        with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server:
            server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
            server.bind(("127.0.0.1", port))
            server.listen(1)
            print(f"Receptor temporal escuchando en 127.0.0.1:{port}...")

            connection, address = server.accept()
            with connection:
                print(f"Conexión recibida de {address[0]}:{address[1]}")
                data = bytearray()
                while not data.endswith(b"\n"):
                    chunk = connection.recv(4096)
                    if not chunk:
                        raise ConnectionError("La conexión terminó antes del salto de línea")
                    data.extend(chunk)

                packet = data.decode("ascii")
                print(f"Paquete recibido: {packet.rstrip(chr(10))}")
        return 0
    except (OSError, ValueError, UnicodeError) as error:
        print(f"Error: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
