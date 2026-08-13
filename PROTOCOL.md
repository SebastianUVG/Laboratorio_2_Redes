# Protocolo del emisor CC3067

## Transporte y codificación

- Transporte: TCP.
- Emisor: cliente TCP; receptor: servidor TCP.
- Codificación del paquete: bytes ASCII (también válidos como UTF-8).
- Cada paquete termina con el byte `0x0A` (`\n`). TCP es un flujo: el receptor debe acumular bytes hasta encontrar ese terminador.

## Formato

```text
TIPO|LONGITUD|TRAMA\n
```

No contiene espacios.

- `TIPO`: exactamente un carácter. `H` = Hamming; `F` = Fletcher (reservado para integración futura).
- Separador: `|` (ASCII `0x7C`).
- `LONGITUD`: entero decimal ASCII, sin signo, igual a la cantidad exacta de caracteres de `TRAMA`.
- `TRAMA`: uno o más caracteres, exclusivamente `0` y `1`.
- Terminador: `\n` (ASCII `0x0A`). No forma parte de `LONGITUD` ni de `TRAMA`.

Ejemplo; el último carácter representado es un salto de línea:

```text
H|12|010010101001\n
```

El emisor transmite únicamente la trama posterior al ruido. No transmite el mensaje original, la trama anterior al ruido, la probabilidad, la semilla ni información sobre los bits alterados.

## Convención Hamming (`H`)

1. La entrada son los bits ASCII del mensaje: cada byte se escribe de su bit más significativo al menos significativo. Por ejemplo, `A` es `01000001`.
2. Para `m` bits de datos se elige el menor `r` que satisface `m + r + 1 <= 2^r`.
3. La trama tiene `m + r` posiciones conceptuales numeradas desde 1.
4. El primer carácter de `TRAMA` corresponde a la posición 1, el segundo a la 2, y así sucesivamente de izquierda a derecha.
5. Las posiciones potencia de dos (`1, 2, 4, 8, ...`) contienen bits de paridad.
6. Los bits de datos se insertan, sin invertir su orden, en las demás posiciones.
7. Se usa paridad par. El bit situado en `2^k` cubre toda posición `i` para la cual `(i & 2^k) != 0`, incluido el propio bit de paridad. Tras calcularlo, el conjunto cubierto contiene una cantidad par de unos.
8. No se agrega un bit de paridad global; no es SECDED.

El ruido se aplica individualmente a todos los bits de la trama Hamming, incluidos los de paridad, antes de construir el paquete.

## Validación sugerida para el receptor

El receptor debe rechazar un paquete si el tipo no es conocido, faltan campos, `LONGITUD` no coincide con la trama, la trama está vacía o contiene caracteres distintos de `0` y `1`.
