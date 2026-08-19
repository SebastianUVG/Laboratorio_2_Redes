from dataclasses import dataclass


@dataclass(frozen=True)
class Packet:
    algorithm: str
    data_bits: int
    frame_bits: int
    frame: str


KNOWN_ALGORITHMS = {"H", "F8", "F16", "F32"}


def _expected_frame_bits(algorithm: str, data_bits: int) -> int:
    if algorithm == "H":
        parity = 0
        capacity = 1
        while capacity < data_bits + parity + 1:
            capacity *= 2
            parity += 1
        return data_bits + parity
    width = {"F8": 8, "F16": 16, "F32": 32}[algorithm]
    remainder = data_bits % width
    padding = 0 if remainder == 0 else width - remainder
    return data_bits + padding + 2 * width


def parse_packet(raw: str) -> Packet:
    if raw.endswith("\n"):
        raw = raw[:-1]
    if raw.endswith("\r"):
        raw = raw[:-1]
    if not raw:
        raise ValueError("paquete vacío")

    parts = raw.split("|")
    if len(parts) != 4:
        raise ValueError("el paquete debe tener exactamente cuatro campos")

    algorithm, data_text, frame_text, frame = parts
    if algorithm not in KNOWN_ALGORITHMS:
        raise ValueError(f"algoritmo desconocido: {algorithm}")
    if not data_text.isdigit() or not frame_text.isdigit():
        raise ValueError("DATA_BITS y FRAME_BITS deben ser enteros decimales")

    data_bits = int(data_text)
    frame_bits = int(frame_text)
    if data_bits == 0 or data_bits % 8 != 0:
        raise ValueError("DATA_BITS debe ser un múltiplo de 8 mayor que cero")
    if frame_bits != len(frame):
        raise ValueError("FRAME_BITS no coincide con la trama")
    if not frame or any(bit not in "01" for bit in frame):
        raise ValueError("la trama debe contener únicamente 0 y 1")
    expected = _expected_frame_bits(algorithm, data_bits)
    if frame_bits != expected:
        raise ValueError("el tamaño de trama no es compatible con el algoritmo")
    return Packet(algorithm, data_bits, frame_bits, frame)
