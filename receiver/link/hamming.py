from dataclasses import dataclass
from typing import Optional


@dataclass
class LinkResult:
    error_detected: bool
    corrected: bool
    valid: bool
    data_bits: Optional[str]
    status: str


def _is_power_of_two(value: int) -> bool:
    return value > 0 and (value & (value - 1)) == 0


def syndrome(frame: str) -> int:
    length = len(frame)
    value = 0
    parity_position = 1
    while parity_position <= length:
        parity = 0
        for position in range(1, length + 1):
            if position & parity_position:
                parity ^= 1 if frame[position - 1] == "1" else 0
        if parity:
            value |= parity_position
        parity_position *= 2
    return value


def extract_data(frame: str) -> str:
    bits = []
    for position in range(1, len(frame) + 1):
        if not _is_power_of_two(position):
            bits.append(frame[position - 1])
    return "".join(bits)


def decode(frame: str, data_bits: int) -> LinkResult:
    if not frame or any(bit not in "01" for bit in frame):
        return LinkResult(True, False, False, None, "trama Hamming inválida")

    syn = syndrome(frame)
    working = frame
    error_detected = syn != 0
    corrected = False

    if syn == 0:
        status = "integridad correcta"
    elif 1 <= syn <= len(frame):
        bits = list(working)
        bits[syn - 1] = "1" if bits[syn - 1] == "0" else "0"
        working = "".join(bits)
        if syndrome(working) != 0:
            return LinkResult(
                True,
                False,
                False,
                None,
                "error detectado; el mensaje no puede corregirse",
            )
        corrected = True
        status = "error detectado y corregido"
    else:
        return LinkResult(
            True,
            False,
            False,
            None,
            "error detectado; el mensaje no puede corregirse",
        )

    extracted = extract_data(working)
    if len(extracted) != data_bits:
        return LinkResult(True, False, False, None, "trama Hamming inválida")
    return LinkResult(error_detected, corrected, True, extracted, status)
