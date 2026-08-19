from dataclasses import dataclass
from typing import Optional, TextIO
import json

from link import decode_hamming, verify_fletcher
from presentation import decode_ascii
from protocol import parse_packet


ALGORITHM_NAMES = {
    "H": "Hamming",
    "F8": "Fletcher-8",
    "F16": "Fletcher-16",
    "F32": "Fletcher-32",
}


@dataclass
class ReceiveResult:
    algorithm: str
    error_detected: bool
    corrected: bool
    valid: bool
    decoded_message: Optional[str]
    status: str
    data_bits: Optional[int]
    frame_bits: Optional[int]


def process_line(raw: str) -> ReceiveResult:
    packet = parse_packet(raw)
    if packet.algorithm == "H":
        link = decode_hamming(packet.frame, packet.data_bits)
    else:
        link = verify_fletcher(packet.frame, packet.data_bits, packet.algorithm)

    message = None
    valid = link.valid
    status = link.status
    if valid and link.data_bits is not None:
        try:
            message = decode_ascii(link.data_bits)
        except ValueError:
            valid = False
            message = None
            status = "error detectado; el mensaje no puede corregirse"

    return ReceiveResult(
        algorithm=packet.algorithm,
        error_detected=link.error_detected,
        corrected=link.corrected,
        valid=valid,
        decoded_message=message,
        status=status,
        data_bits=packet.data_bits,
        frame_bits=packet.frame_bits,
    )


def format_result(result: ReceiveResult) -> str:
    lines = [
        f"Algoritmo: {ALGORITHM_NAMES.get(result.algorithm, result.algorithm)}",
        f"Estado: {result.status}",
    ]
    if result.valid and result.decoded_message is not None:
        lines.append(f"Mensaje: {result.decoded_message}")
    return "\n".join(lines)


def result_to_json(result: ReceiveResult) -> dict:
    return {
        "algorithm": result.algorithm,
        "dataBits": result.data_bits,
        "frameBits": result.frame_bits,
        "errorDetected": result.error_detected,
        "corrected": result.corrected,
        "valid": result.valid,
        "decodedMessage": result.decoded_message if result.valid else None,
    }


def handle_line(raw: str, log_file: Optional[TextIO] = None) -> None:
    try:
        result = process_line(raw)
        print(format_result(result))
        print()
        record = result_to_json(result)
    except ValueError as error:
        print(f"Error: paquete inválido: {error}")
        print()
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
    if log_file is not None:
        log_file.write(json.dumps(record, ensure_ascii=True) + "\n")
        log_file.flush()
