from __future__ import annotations

from typing import Callable, Optional
import socket
import threading


class TcpServer:
    def __init__(
        self,
        host: str,
        port: int,
        on_line: Callable[[str], None],
        quiet: bool = False,
    ) -> None:
        self._host = host
        self._port = port
        self._on_line = on_line
        self._quiet = quiet
        self._socket: Optional[socket.socket] = None
        self._stop = threading.Event()
        self._ready = threading.Event()
        self._bound_port = port

    @property
    def port(self) -> int:
        return self._bound_port

    def start_background(self) -> threading.Thread:
        thread = threading.Thread(target=self.serve_forever, daemon=True)
        thread.start()
        if not self._ready.wait(timeout=3):
            raise RuntimeError("el receptor no llegó a escuchar")
        return thread

    def stop(self) -> None:
        self._stop.set()
        if self._socket is not None:
            try:
                self._socket.close()
            except OSError:
                pass

    def serve_forever(self) -> None:
        with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server:
            self._socket = server
            server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
            server.bind((self._host, self._port))
            self._bound_port = server.getsockname()[1]
            server.listen()
            server.settimeout(0.5)
            self._ready.set()
            print(f"Receptor escuchando en {self._host}:{self._bound_port}...")
            while not self._stop.is_set():
                try:
                    connection, address = server.accept()
                except socket.timeout:
                    continue
                except OSError:
                    if self._stop.is_set():
                        break
                    raise
                if not self._quiet:
                    print(f"Conexión recibida de {address[0]}:{address[1]}")
                try:
                    self._handle_client(connection)
                except Exception as error:
                    print(f"Error de conexión: {error}")
                finally:
                    connection.close()

    def _handle_client(self, connection: socket.socket) -> None:
        buffer = bytearray()
        connection.settimeout(30)
        while not self._stop.is_set():
            try:
                chunk = connection.recv(4096)
            except socket.timeout:
                break
            if not chunk:
                break
            buffer.extend(chunk)
            while True:
                newline = buffer.find(b"\n")
                if newline < 0:
                    break
                raw = bytes(buffer[: newline + 1])
                del buffer[: newline + 1]
                try:
                    self._on_line(raw.decode("ascii"))
                except UnicodeError:
                    print("Error: el paquete no es ASCII")
        if buffer:
            print("Error: la conexión terminó antes del salto de línea")
