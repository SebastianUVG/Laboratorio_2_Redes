# Emisor — Laboratorio 2 de CC3067 Redes

Aplicación de consola en C++17 que convierte un mensaje a bits ASCII, añade redundancia Hamming con paridad par, simula ruido independiente por bit y transmite la trama resultante a un receptor externo mediante TCP.

## Arquitectura

```text
Aplicación → Presentación → Enlace (Hamming) → Ruido → Protocolo → TCP
```

- `application`: entrada, validación y presentación de métricas.
- `presentation`: codificación de cada byte a ocho bits, de MSB a LSB.
- `link`: interfaz extensible `LinkAlgorithm` e implementación manual de Hamming.
- `noise`: inversión probabilística independiente de cada bit con `<random>`; admite semilla fija para pruebas.
- `protocol`: serialización de texto independiente del lenguaje.
- `transmission`: cliente TCP IPv4 con envío completo aunque `send()` escriba parcialmente.

Fletcher está reservado como tipo `F`, pero no se ofrece en la interfaz hasta contar con una implementación completa. Puede incorporarse implementando `LinkAlgorithm`, sin modificar presentación, ruido, protocolo ni transporte.

## Compilación y pruebas en WSL

Se requiere CMake 3.16 o posterior y un compilador C++17 instalados dentro de WSL:

```bash
cmake -S . -B build-wsl
cmake --build build-wsl
ctest --test-dir build-wsl --output-on-failure
```

## Ejecución

Primero debe existir un receptor TCP escuchando. En Linux, después de compilar:

```bash
./build-wsl/emisor
```

El programa solicita mensaje, algoritmo, probabilidad de error, IPv4 y puerto. Muestra localmente los bits antes y después del ruido y estas métricas:

- `dataBits`: bits ASCII originales.
- `transmittedBits`: bits de la trama producida por el algoritmo de enlace.
- `redundancyBits`: `transmittedBits - dataBits`.
- `bitsChanged`: bits invertidos por el simulador.

Ejemplo de entradas:

```text
Mensaje: Hola
Seleccione: 1
Probabilidad de error [0.0 - 1.0]: 0.01
IP receptor (IPv4): 127.0.0.1
Puerto: 5000
```

## Hamming

Para `m` bits se calcula el menor `r` que cumple `m + r + 1 <= 2^r`. Las posiciones conceptuales comienzan en 1; las potencias de dos contienen paridad y las demás conservan los datos en orden. Se utiliza paridad par y no se agrega paridad global. La salida no se limita a Hamming(7,4).

El emisor no detecta ni corrige los errores introducidos, y no informa sus posiciones al receptor. Esa responsabilidad pertenece al receptor.

## Ruido

Después de Hamming, cada bit —incluidos los de redundancia— se invierte independientemente con probabilidad `p`. `p=0` conserva toda la trama y `p=1` la invierte por completo.

## Protocolo y TCP

El formato exacto es:

```text
TIPO|LONGITUD|TRAMA\n
```

Por ejemplo:

```text
H|12|010010101001\n
```

`H` identifica Hamming y `F` queda reservado para Fletcher. `LONGITUD` cuenta exclusivamente los caracteres binarios de `TRAMA`. Se transmite la trama posterior al ruido. El emisor actúa como cliente TCP, abre una conexión, envía todos los bytes y la cierra; el receptor actúa como servidor y delimita paquetes mediante `\n`.

La especificación completa e independiente de C++ está en [PROTOCOL.md](PROTOCOL.md).

Para instrucciones paso a paso de compilación, pruebas y conexión con un receptor temporal o definitivo, consulta [EJECUCION.md](EJECUCION.md).
