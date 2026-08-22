# Cómo ejecutar el laboratorio en WSL

Todos los comandos se ejecutan en una terminal WSL ubicada en la raíz del repositorio.

## 1. Entrar al proyecto

```bash
cd /mnt/c/Users/sebas/OneDrive/Escritorio/Github/Redes/Laboratorio_2_Redes
```

## 2. Compilar

```bash
cmake -S . -B build-wsl
cmake --build build-wsl
```

El emisor queda en:

```text
build-wsl/emisor
```

## 3. Ejecutar todas las pruebas

```bash
ctest --test-dir build-wsl --output-on-failure
```

El resultado esperado es:

```text
100% tests passed, 0 tests failed out of 3
```

## 4. Probar emisor y receptor manualmente

Abre dos terminales WSL en la raíz del repositorio.

### Terminal 1: receptor Python

```bash
python3 receiver/main.py --host 127.0.0.1 --port 5000
```

El receptor permanece escuchando y acepta varios envíos. Se detiene con `Ctrl+C`.

### Terminal 2: emisor C++ interactivo

```bash
./build-wsl/emisor
```

El programa solicita:

1. Mensaje.
2. Hamming o Fletcher.
3. Tamaño 8, 16 o 32 si eliges Fletcher.
4. Probabilidad de error entre 0 y 1.
5. IP: `127.0.0.1`.
6. Puerto: `5000`.

## 5. Pruebas manuales recomendadas

Conserva el receptor de la Terminal 1 ejecutándose y lanza cada comando desde la Terminal 2.

### Hamming sin ruido

```bash
./build-wsl/emisor \
  --message "Hola" \
  --algorithm H \
  --error-probability 0 \
  --host 127.0.0.1 \
  --port 5000 \
  --seed 1
```

El receptor debe mostrar `Mensaje: Hola` y estado sin errores.

### Hamming con exactamente un bit alterado

```bash
./build-wsl/emisor \
  --message "Hola" \
  --algorithm H \
  --flip-bit 3 \
  --host 127.0.0.1 \
  --port 5000
```

El receptor debe detectar el error, corregirlo y mostrar `Mensaje: Hola`.

### Fletcher-8 sin ruido

```bash
./build-wsl/emisor \
  --message "Hola" \
  --algorithm F8 \
  --error-probability 0 \
  --host 127.0.0.1 \
  --port 5000 \
  --seed 1
```

El receptor debe aceptar y mostrar `Hola`.

### Fletcher-8 con exactamente un bit alterado

```bash
./build-wsl/emisor \
  --message "Hola" \
  --algorithm F8 \
  --flip-bit 0 \
  --host 127.0.0.1 \
  --port 5000
```

El receptor debe detectar el error, rechazar la trama y no mostrar un mensaje decodificado.

Puedes repetir las dos pruebas Fletcher con `F16` y `F32`.

## 6. Ejecutar los experimentos del informe

El script inicia internamente un receptor local; no necesitas abrir `receiver/main.py`.

Corrida corta:

```bash
python3 tools/run_experiments.py --emisor ./build-wsl/emisor --quick
```

Corrida completa de 25 200 transmisiones:

```bash
python3 tools/run_experiments.py --emisor ./build-wsl/emisor
```

Los datos se guardan en:

```text
results/experiment_results.csv
results/receiver.jsonl
```

Para generar las gráficas dentro de WSL se requiere Matplotlib:

```bash
sudo apt update
sudo apt install python3-matplotlib
python3 tools/plot_results.py
```

Las figuras quedan en `results/plots/`.

## 7. Usar un receptor en otra computadora

El receptor debe iniciarse antes que el emisor y escuchar en todas sus interfaces:

```bash
python3 receiver/main.py --host 0.0.0.0 --port 5000
```

En el emisor reemplaza `127.0.0.1` por la IPv4 de la computadora receptora. Ambos equipos deben utilizar el mismo puerto y el firewall del receptor debe permitir conexiones TCP entrantes.

## 8. Informe

El informe editable se encuentra en `INFORME.md` y la entrega generada en `INFORME.pdf`. Antes de entregar deben sustituirse los nombres y carnés de la portada y personalizarse el comentario grupal.
