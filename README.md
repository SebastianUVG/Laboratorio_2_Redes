# Laboratorio 2 de CC3067 Redes

Emisor en **C++17** y receptor en **Python 3**. El emisor convierte un mensaje a bits ASCII, añade Hamming o Fletcher (8/16/32), simula ruido por bit y lo envía por TCP. El receptor verifica la integridad, corrige un error Hamming cuando es posible y muestra el mensaje o un error.

Los comandos de este README se ejecutan **dentro de Linux**: una distribución nativa o una terminal **WSL**. No uses PowerShell ni CMD para compilar.

## Requisitos

- CMake 3.16 o posterior
- Compilador C++17 (`g++`)
- Python 3
- `matplotlib` solo si vas a generar las gráficas

Comprueba que las herramientas existen:

```bash
cmake --version
g++ --version
python3 --version
```

---



## Linux nativo



### 1. Instalar dependencias

Ubuntu, Debian o similares:

```bash
sudo apt update
sudo apt install build-essential cmake python3 python3-matplotlib
```

Fedora:

```bash
sudo dnf install gcc-c++ cmake python3 python3-matplotlib
```



### 2. Entrar al repositorio y compilar

```bash
cd Laboratorio_2_Redes
cmake -S . -B build
cmake --build build
```

El emisor queda en `build/emisor`.

### 3. Probar

Terminal 1 — receptor:

```bash
python3 receiver/main.py --host 0.0.0.0 --port 5000
```

Terminal 2 — emisor interactivo:

```bash
./build/emisor
```

O sin menú:

```bash
./build/emisor \
  --message "Hola" \
  --algorithm H \
  --error-probability 0 \
  --host 127.0.0.1 \
  --port 5000
```

`--algorithm` puede ser `H`, `F8`, `F16` o `F32`. El receptor se detiene con `Ctrl+C`.

---



## WSL

Compila y ejecuta **dentro de WSL**, aunque el código esté en una carpeta de Windows. CMake, `g++` y Python de Windows no sirven para este flujo.

### 1. Abrir una terminal WSL

Desde VS Code o Cursor, usa la extensión WSL y abre una terminal integrada. Debe mostrar un kernel Linux:

```bash
uname -a
```

Si abriste WSL a mano y el repo está en Windows:

```bash
cd /mnt/c/Users/<tu-usuario>/ruta/al/Laboratorio_2_Redes
```

Confirma que ves `CMakeLists.txt`, `src` y `receiver`:

```bash
ls
```



### 2. Instalar dependencias dentro de WSL

Aunque CMake o Python existan en Windows, hay que instalarlos otra vez en la distro:

```bash
sudo apt update
sudo apt install build-essential cmake python3 python3-matplotlib
```

Fedora en WSL:

```bash
sudo dnf install gcc-c++ cmake python3 python3-matplotlib
```



### 3. Compilar en una carpeta aparte

Usa `build-wsl` para no mezclar binarios Linux con un `build` de Windows:

```bash
cmake -S . -B build-wsl
cmake --build build-wsl
```

El emisor queda en `build-wsl/emisor`. No ejecutes un `.exe` generado en Windows.

### 4. Probar

Abre **dos** terminales WSL en la misma carpeta del proyecto.

Terminal 1 — receptor:

```bash
python3 receiver/main.py --host 0.0.0.0 --port 5000
```

Terminal 2 — emisor:

```bash
./build-wsl/emisor
```

O:

```bash
./build-wsl/emisor \
  --message "Hola" \
  --algorithm H \
  --error-probability 0 \
  --host 127.0.0.1 \
  --port 5000
```

`127.0.0.1` funciona cuando emisor y receptor corren en la misma distro WSL.

Si el receptor está en Windows y el emisor en WSL, prueba primero `127.0.0.1`. Si no conecta:

```bash
ip route show default
```

La IP después de `via` suele ser la del host Windows. El firewall de Windows debe permitir el puerto TCP.

---



## Tests

Linux:

```bash
ctest --test-dir build --output-on-failure
python3 -m unittest discover receiver/tests -v
python3 tests/test_e2e.py
```

WSL:

```bash
ctest --test-dir build-wsl --output-on-failure
python3 -m unittest discover receiver/tests -v
EMISOR_PATH=./build-wsl/emisor python3 tests/test_e2e.py
```



## Experimentos y gráficas

Con el emisor ya compilado:

```bash
python3 tools/run_experiments.py --emisor ./build/emisor
python3 tools/plot_results.py
```

En WSL, cambia la ruta del binario:

```bash
python3 tools/run_experiments.py --emisor ./build-wsl/emisor
python3 tools/plot_results.py
```

Salida (local; no se sube al repositorio):

```text
results/experiment_results.csv
results/plots/
```

Corrida corta:

```bash
python3 tools/run_experiments.py --emisor ./build/emisor --quick
```



## Errores frecuentes


| Síntoma                                           | Qué hacer                                                                                                                                  |
| ------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------ |
| `cmake: command not found`                        | Instalar CMake **dentro** de Linux/WSL, no solo en Windows.                                                                                |
| `./build-wsl/emisor: No such file or directory`   | Compilar primero y estar en la raíz del repo.                                                                                              |
| `Permission denied` o error de formato ejecutable | Estás lanzando un binario de Windows. Usa `build-wsl` en WSL.                                                                              |
| `Connection refused`                              | El receptor debe estar escuchando antes, con la misma IP y puerto.                                                                         |
| `Address already in use`                          | Cambia el puerto en receptor y emisor.                                                                                                     |
| `Clock skew detected`                             | Típico al compilar desde `/mnt/c` (OneDrive). Si los tests pasan, se puede ignorar. Si no, mueve el repo a `~/` dentro de WSL y recompila. |


El formato de los paquetes está en [PROTOCOL.md](PROTOCOL.md).

La ejecución paso a paso está en [EJECUCION.md](EJECUCION.md). 
