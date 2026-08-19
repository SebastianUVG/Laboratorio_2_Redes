from .hamming import LinkResult

WORD_WIDTHS = {"F8": 8, "F16": 16, "F32": 32}


def _bits_to_int(bits: str) -> int:
    value = 0
    for bit in bits:
        value = (value << 1) | (1 if bit == "1" else 0)
    return value


def _int_to_bits(value: int, width: int) -> str:
    return f"{value:0{width}b}"


def checksum(padded_bits: str, word_width: int) -> str:
    if len(padded_bits) % word_width != 0:
        raise ValueError("Fletcher requiere un múltiplo del tamaño de bloque")
    modulus = (1 << word_width) - 1
    sum1 = 0
    sum2 = 0
    for offset in range(0, len(padded_bits), word_width):
        word = _bits_to_int(padded_bits[offset:offset + word_width])
        sum1 = (sum1 + word) % modulus
        sum2 = (sum2 + sum1) % modulus
    return _int_to_bits(sum2, word_width) + _int_to_bits(sum1, word_width)


def encode(data_bits: str, algorithm: str) -> str:
    word_width = WORD_WIDTHS[algorithm]
    remainder = len(data_bits) % word_width
    padding = 0 if remainder == 0 else word_width - remainder
    padded = data_bits + ("0" * padding)
    return padded + checksum(padded, word_width)


def verify(frame: str, data_bits: int, algorithm: str) -> LinkResult:
    if algorithm not in WORD_WIDTHS:
        return LinkResult(True, False, False, None, "algoritmo Fletcher desconocido")
    word_width = WORD_WIDTHS[algorithm]
    checksum_bits = 2 * word_width
    if len(frame) <= checksum_bits:
        return LinkResult(True, False, False, None, "trama Fletcher inválida")

    payload_padded = frame[:-checksum_bits]
    received = frame[-checksum_bits:]
    if len(payload_padded) % word_width != 0:
        return LinkResult(True, False, False, None, "trama Fletcher inválida")
    if data_bits > len(payload_padded):
        return LinkResult(True, False, False, None, "trama Fletcher inválida")

    calculated = checksum(payload_padded, word_width)
    if calculated != received:
        return LinkResult(
            True,
            False,
            False,
            None,
            "error detectado; el mensaje no puede corregirse",
        )
    return LinkResult(False, False, True, payload_padded[:data_bits], "integridad correcta")
