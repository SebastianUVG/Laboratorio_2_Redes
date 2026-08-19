# Protocolo emisor/receptor CC3067

## Transporte y codificación

- Transporte: TCP.
- Emisor: cliente TCP; receptor: servidor TCP.
- Codificación del paquete: bytes ASCII (también válidos como UTF-8).
- Cada paquete termina con el byte `0x0A` (`\n`). TCP es un flujo: el receptor debe acumular bytes hasta encontrar ese terminador.
- Un cliente puede enviar varios paquetes en la misma conexión o una conexión por paquete. El receptor permanece escuchando.

## Formato

```text
ALGORITMO|DATA_BITS|FRAME_BITS|TRAMA\n
```

No contiene espacios.

- `ALGORITMO`: uno de `H`, `F8`, `F16`, `F32`.
- Separador: `|` (ASCII `0x7C`).
- `DATA_BITS`: entero decimal ASCII, sin signo. Cantidad de bits ASCII del mensaje original, **antes** de padding y redundancia. Debe ser mayor que cero y múltiplo de 8.
- `FRAME_BITS`: entero decimal ASCII, sin signo. Igual a la cantidad exacta de caracteres de `TRAMA`.
- `TRAMA`: uno o más caracteres, exclusivamente `0` y `1`. Es la salida de la capa de enlace **después** de aplicar ruido.
- Terminador: `\n` (ASCII `0x0A`). No forma parte de `DATA_BITS`, `FRAME_BITS` ni `TRAMA`.

El ruido solo altera `TRAMA`, nunca el encabezado.

No se transmite el mensaje original, la probabilidad de error, la semilla, las posiciones alteradas, el checksum por separado ni el síndrome Hamming.

## Algoritmos

| `ALGORITMO` | Significado | Padding | Integridad |
|---|---|---|---|
| `H` | Hamming, paridad par, sin paridad global | 0 | `r` bits de paridad |
| `F8` | Fletcher con palabras de 8 bits | 0, porque los datos ya van en múltiplos de 8 | 16 bits |
| `F16` | Fletcher con palabras de 16 bits | ceros al final hasta múltiplo de 16 | 32 bits |
| `F32` | Fletcher con palabras de 32 bits | ceros al final hasta múltiplo de 32 | 64 bits |

`FRAME_BITS` debe coincidir con:

```text
DATA_BITS + paddingBits + integrityBits
```

## Convención ASCII

Cada carácter del mensaje se escribe como 8 bits, del más significativo al menos significativo.

Ejemplos:

```text
A    -> 01000001
AB   -> 0100000101000010
Hola -> 01001000011011110110110001100001
```

## Convención Hamming (`H`)

1. La entrada son los bits ASCII del mensaje.
2. Para `m` bits de datos se elige el menor `r` que satisface `m + r + 1 <= 2^r`.
3. La trama tiene `m + r` posiciones conceptuales numeradas desde 1.
4. El primer carácter de `TRAMA` corresponde a la posición 1.
5. Las posiciones potencia de dos (`1, 2, 4, 8, ...`) contienen bits de paridad.
6. Los bits de datos se insertan, sin invertir su orden, en las demás posiciones.
7. Se usa paridad par. El bit situado en `2^k` cubre toda posición `i` para la cual `(i & 2^k) != 0`, incluido el propio bit de paridad.
8. No se agrega un bit de paridad global; no es SECDED.

El receptor calcula el síndrome. Si es 0, no hay error detectable. Si está entre 1 y la longitud de la trama, corrige ese bit. Si queda fuera de la trama, el error no es procesable.

Hamming simple solo garantiza corrección de un bit. Varios errores pueden producir una corrección equivocada o un síndrome fuera de rango.

## Convención Fletcher (`F8`, `F16`, `F32`)

El tamaño configurado `w ∈ {8, 16, 32}` es el ancho de cada palabra de entrada.

1. Se conserva `DATA_BITS` con el tamaño original.
2. Se agregan ceros **al final** hasta completar un múltiplo de `w`.
3. Se calculan dos acumuladores `sum1` y `sum2`, inicializados en 0, con

```text
MOD = 2^w - 1
sum1 = (sum1 + word) mod MOD
sum2 = (sum2 + sum1) mod MOD
```

Cada `word` se lee de izquierda a derecha, bit más significativo primero.

4. El checksum tiene `2w` bits y se serializa como `sum2 || sum1`.
5. La trama es `DATOS_CON_PADDING || CHECKSUM`.

El receptor vuelve a calcular el checksum sobre el payload con padding. Si no coincide, reporta error y **no** entrega texto. No intenta corregir.

El padding se elimina recortando a `DATA_BITS`. No se infiere observando ceros finales.

Las sumas intermedias usan un entero de al menos 64 bits para evitar overflow antes del módulo, en particular en `F32`.

## Ejemplos válidos

Mensaje `A`, Hamming, sin ruido:

```text
H|8|12|100010010001\n
```

Mensaje `A`, Fletcher-8, sin ruido:

```text
F8|8|24|010000010100000101000001\n
```

Mensaje `A`, Fletcher-16, sin ruido (8 bits de padding):

```text
F16|8|48|010000010000000001000001000000000100000100000000\n
```

Mensaje `A`, Fletcher-32, sin ruido (24 bits de padding):

```text
F32|8|96|010000010000000000000000000000000100000100000000000000000000000001000001000000000000000000000000\n
```

## Ejemplos inválidos

```text
H|8|12|10001001000x\n
H|7|12|100010010001\n
H|8|11|100010010001\n
F8|8|16|0100000101000001\n
X|8|12|100010010001\n
H|8|12\n
```

## Validación

Emisor y receptor rechazan el paquete si:

- el algoritmo no es conocido;
- faltan campos o hay campos extra;
- `DATA_BITS` no es un múltiplo de 8 mayor que cero;
- `FRAME_BITS` no coincide con `len(TRAMA)`;
- `TRAMA` está vacía o contiene caracteres distintos de `0` y `1`;
- el tamaño de trama no es compatible con el algoritmo declarado.
