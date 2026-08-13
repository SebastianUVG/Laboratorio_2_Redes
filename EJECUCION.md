# Guía de ejecución en WSL

Todos los comandos de esta guía se ejecutan dentro de una terminal WSL

## 1. Abrir el proyecto en WSL

Si abriste el proyecto mediante la extensión **WSL** de VS Code, abre una terminal integrada y confirma que sea Linux:

```bash
uname -a
pwd
```

Si abriste una terminal WSL manualmente, entra al repositorio montado desde Windows:

```bash
cd /mnt/c/Users/sebas/OneDrive/Escritorio/Github/Redes/Laboratorio_2_Redes
```

Confirma que estás en la carpeta correcta:

```bash
ls
```

Debes ver `CMakeLists.txt`, `README.md`, `PROTOCOL.md`, `src` y `tests`.

## 2. Comprobar herramientas

CMake, el compilador y Python deben estar instalados dentro de WSL, aunque también estén instalados en Windows:

```bash
cmake --version
g++ --version
python3 --version
```

Si falta alguna herramienta en Ubuntu o Debian WSL:

```bash
sudo apt update
sudo apt install build-essential cmake python3
```

## 3. Configurar y compilar

Usaremos `build-wsl` para no mezclar los binarios Linux con los binarios Windows que pudieran existir en `build`:

```bash
cmake -S . -B build-wsl
cmake --build build-wsl
```

Los ejecutables resultantes serán:

```text
build-wsl/emisor
build-wsl/sender_tests
```

Después de modificar código normalmente solo necesitas volver a compilar:

```bash
cmake --build build-wsl
```

## 4. Ejecutar las pruebas automáticas

```bash
ctest --test-dir build-wsl --output-on-failure
```

El resultado esperado es:

```text
100% tests passed, 0 tests failed out of 1
```

También puedes ejecutar directamente las pruebas:

```bash
./build-wsl/sender_tests
```

La salida esperada es:

```text
Todas las pruebas pasaron.
```

## 5. Probar ahora sin el receptor definitivo

El emisor es un cliente TCP, así que necesita un servidor escuchando antes de conectarse. Para hacer una prueba inmediata, el repositorio incluye `tools/test_receiver.py`. Este script solamente recibe e imprime el paquete; no es el receptor final y no implementa Hamming.

### Terminal WSL 1: iniciar el receptor temporal

Desde la raíz del proyecto:

```bash
python3 tools/test_receiver.py 5000
```

Debe aparecer:

```text
Receptor temporal escuchando en 127.0.0.1:5000...
```

Deja esa terminal abierta.

### Terminal WSL 2: iniciar el emisor

Abre otra terminal WSL en la raíz del mismo proyecto y ejecuta:

```bash
./build-wsl/emisor
```

Para la primera prueba introduce exactamente:

```text
Mensaje: A

Algoritmo:
1. Hamming
2. Fletcher (no disponible)
Seleccione: 1

Probabilidad de error [0.0 - 1.0]: 0
IP receptor (IPv4): 127.0.0.1
Puerto: 5000
```

Como la probabilidad es `0`, el emisor debe transmitir:

```text
H|12|100010010001
```

La Terminal 1 debe mostrar:

```text
Paquete recibido: H|12|100010010001
```

El receptor temporal termina después de recibir un paquete. Para repetir la prueba debes volver a iniciarlo.

## 6. Probar el ruido

Vuelve a iniciar el receptor temporal:

```bash
python3 tools/test_receiver.py 5000
```

Ejecuta nuevamente el emisor en la otra terminal:

```bash
./build-wsl/emisor
```

Puedes probar estas probabilidades:

- `0`: ningún bit cambia.
- `1`: todos los bits cambian.
- `0.01`, `0.1` o `0.5`: cada bit cambia independientemente de forma aleatoria.

Para el mensaje `A`, con probabilidad `1`, se espera:

```text
Antes del ruido:   100010010001
Después del ruido: 011101101110
Paquete:            H|12|011101101110
```

## 7. Cuando exista el receptor definitivo

El orden de ejecución siempre será:

1. Iniciar el receptor como servidor TCP.
2. Dejarlo escuchando en el puerto elegido.
3. Iniciar el emisor.
4. Introducir la IPv4 y el mismo puerto del receptor.
5. Confirmar que el receptor recibió una línea completa terminada en `\n`.

### Emisor y receptor en la misma distribución WSL

Usa:

```text
IP receptor: 127.0.0.1
```

### Emisor y receptor en computadoras distintas

El receptor debe escuchar en `0.0.0.0` o en su dirección de red, no únicamente en `127.0.0.1`. En el emisor introduce la IPv4 local de la computadora receptora, por ejemplo:

```text
IP receptor: 192.168.1.25
Puerto: 5000
```

Ambas computadoras deben estar conectadas a una red que permita comunicación entre ellas. El firewall del equipo receptor debe permitir conexiones TCP entrantes al puerto elegido.

### Receptor en Windows y emisor en WSL

Primero prueba con `127.0.0.1`, ya que WSL normalmente permite acceder mediante `localhost` a servicios de Windows. Si no funciona, obtén desde WSL la dirección del host Windows:

```bash
ip route show default
```

La dirección que aparece después de `via` es normalmente la IPv4 que debes introducir en el emisor. El receptor de Windows debe aceptar conexiones en esa interfaz y su firewall debe permitir el puerto.

### Acuerdo con el desarrollador del receptor

El receptor debe implementar exactamente [PROTOCOL.md](PROTOCOL.md), especialmente:

- Transporte TCP.
- Formato `TIPO|LONGITUD|TRAMA\n`.
- Lectura hasta encontrar `\n` porque TCP entrega un flujo de bytes.
- Validación de que `LONGITUD` coincide con la cantidad de bits.
- Posiciones Hamming numeradas desde 1 y ordenadas de izquierda a derecha.
- Bits de paridad en posiciones potencia de dos.
- Paridad par.

## 8. Errores frecuentes

### `cmake: command not found`

CMake no está instalado dentro de WSL:

```bash
sudo apt update
sudo apt install cmake build-essential
```

### `./build-wsl/emisor: No such file or directory`

No se compiló el proyecto o estás en otra carpeta. Ejecuta:

```bash
cmake -S . -B build-wsl
cmake --build build-wsl
ls -l build-wsl/emisor
```

### `Permission denied`

Comprueba que intentas ejecutar el binario Linux de `build-wsl`, no un `.exe` de Windows:

```bash
./build-wsl/emisor
```

### `No se pudo conectar al receptor: Connection refused`

El receptor no está escuchando, el puerto no coincide o se utilizó una IP incorrecta. Inicia primero el receptor y comprueba ambos valores.

### `Address already in use`

Otro proceso ya está usando el puerto. Elige otro, por ejemplo `5001`, tanto en el receptor como en el emisor.

### `Clock skew detected`

Puede aparecer una advertencia de reloj al compilar desde `/mnt/c`, especialmente si la carpeta está sincronizada con OneDrive. Si la compilación termina y las pruebas pasan, la advertencia no afecta esta ejecución. Si provoca compilaciones inconsistentes, reconstruye `build-wsl` como se indica en la siguiente sección.

## 9. Volver a configurar desde cero

Si la configuración de `build-wsl` queda obsoleta, elimina únicamente esa carpeta y vuelve a compilar:

```bash
rm -rf build-wsl
cmake -S . -B build-wsl
cmake --build build-wsl
ctest --test-dir build-wsl --output-on-failure
```
