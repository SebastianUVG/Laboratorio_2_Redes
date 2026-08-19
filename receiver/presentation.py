def decode_ascii(bits: str) -> str:
    if not bits:
        raise ValueError("no hay bits de datos para decodificar")
    if len(bits) % 8 != 0:
        raise ValueError("la cantidad de bits de datos debe ser múltiplo de 8")
    if any(bit not in "01" for bit in bits):
        raise ValueError("los bits de presentación deben ser 0 o 1")

    characters = []
    for offset in range(0, len(bits), 8):
        characters.append(chr(int(bits[offset:offset + 8], 2)))
    return "".join(characters)


def encode_ascii(message: str) -> str:
    if not message:
        raise ValueError("el mensaje no puede estar vacío")
    return "".join(f"{ord(character) & 0xFF:08b}" for character in message)
