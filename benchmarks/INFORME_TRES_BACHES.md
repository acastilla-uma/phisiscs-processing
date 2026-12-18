# Testbench de tres baches

El ensayo usa el HMMWV, la malla de contacto y el paso fijo de 2 ms del simulador. Cada plataforma ejecuta un calentamiento, cinco repeticiones sin CSV y una captura con señales y referencias de las ruedas. Reserva la máquina para el ensayo durante las pasadas y usa una configuración optimizada en ambas. La comparación incluye las diferencias de hardware, sistema operativo, compilador y compilación de Chrono.

Se requiere Python 3.8 o posterior y Chrono 10 con Vehicle, Vehicle Models y Bullet. Usa la misma revisión de Chrono, los datos de esa revisión y opciones equivalentes de Chrono en ambos equipos. Anota la revisión exacta y el origen de los datos en `--chrono` con el mismo texto en ambas plataformas. En `--toolchain` registra el compilador, versión y configuración reales. Los ejemplos colocan las capturas en carpetas nuevas. Cambia el sufijo para repetir un ensayo.

## Banana Pi

La ruta de Chrono corresponde al inventario de la placa. Ajusta `Chrono_DIR` si usas otra instalación. Genera la malla una vez y copia **el mismo OBJ** en modo binario a Windows junto con el código fuente actualizado. El ensayo verifica el SHA-256 del archivo.

```bash
cd /users/acastilla/physics-processing || exit 1
BENCH_CHRONO_ID='REEMPLAZAR por revisión de Chrono y origen de datos'
mkdir -p benchmark-results &&
cmake -S . -B build-bench-banana -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DPROFILE_FRAME_POINTERS=OFF -DChrono_DIR=/users/acastilla/chrono/build/cmake &&
cmake --build build-bench-banana --config RelWithDebInfo --parallel 2 &&
./build-bench-banana/generate_three_bumps benchmark-results/three_bumps.obj &&
python3 benchmarks/three_bumps.py run 'Banana Pi' \
  build-bench-banana/simulate_three_bumps benchmark-results/three_bumps.obj \
  benchmark-results/banana --chrono "$BENCH_CHRONO_ID" \
  --cpu 'SpacemiT X60' --toolchain 'GCC 14.2.0 RelWithDebInfo'
```

## Windows

Abre PowerShell en la raíz de la copia de trabajo. El ejemplo usa el generador de Visual Studio de CMake con MSVC x64. Indica el directorio que contiene `ChronoConfig.cmake` y añade al PATH el directorio de las DLL de esa instalación de Chrono si enlazas bibliotecas compartidas. Si CMake apunta a rutas de datos que no existen en ese equipo, configura `CHRONO_DATA_PATH` y `CHRONO_VEHICLE_DATA_PATH` con las rutas locales. Copia el OBJ de Banana Pi en `benchmark-results\three_bumps.obj`.

```powershell
$BenchChronoDir = 'C:\ruta\chrono\lib\cmake\Chrono'
$BenchChronoId = 'REEMPLAZAR por revisión de Chrono y origen de datos'
$BenchToolchain = 'MSVC REEMPLAZAR_VERSION RelWithDebInfo x64'
$BenchCpu = (Get-CimInstance Win32_Processor | Select-Object -ExpandProperty Name) -join ', '
cmake -S . -B build-bench-windows -A x64 -DPROFILE_FRAME_POINTERS=OFF "-DChrono_DIR=$BenchChronoDir"
if ($LASTEXITCODE -ne 0) { throw 'Falló la configuración de CMake' }
cmake --build build-bench-windows --config RelWithDebInfo --parallel 2
if ($LASTEXITCODE -ne 0) { throw 'Falló la compilación' }
py -3 benchmarks/three_bumps.py run Windows `
  build-bench-windows/RelWithDebInfo/simulate_three_bumps.exe benchmark-results/three_bumps.obj `
  benchmark-results/windows --chrono "$BenchChronoId" --cpu "$BenchCpu" --toolchain "$BenchToolchain"
if ($LASTEXITCODE -ne 0) { throw 'Falló la captura del testbench' }
```

## Informe comparativo

**Estado actual.** Pendiente de las capturas de Banana Pi y Windows con este protocolo. Cada carpeta de captura contiene `run.json`, `trace.csv` y los logs de cada pasada. El código de salida 2 del simulador se conserva como resultado diagnóstico si no llega al tercer bache.

Copia la carpeta `benchmark-results/windows` al directorio compartido y genera el informe desde la placa. También puedes ejecutar el mismo subcomando con `py -3` en Windows si ambas carpetas están allí.

```bash
cd /users/acastilla/physics-processing || exit 1
python3 benchmarks/three_bumps.py report benchmark-results/banana \
  benchmark-results/windows benchmark-results/INFORME_TRES_BACHES.md
```

| Dimensión | Resultado que genera el informe |
| --- | --- |
| Rendimiento | Mediana y rango para segundos de proceso y de bucle, pasos/s, factor de tiempo real y latencia de IMU, estimador y física. |
| Cobertura | Pasos, avance máximo y parada, con aviso si las cargas difieren o alguna pasada queda antes del tercer bache. |
| Concordancia | Sesgo, MAE, RMSE y error máximo de trayectoria, IMU e indicadores, para todo el intervalo común y por bache. |
| Precisión frente a Chrono | Los mismos errores para LTR y ZMP frente a fuerzas y centro de presión de las ruedas, con cobertura de muestras válidas. |

El ZMP del estimador y el centro de presión de las ruedas son magnitudes distintas, especialmente durante transitorios. La comparación cuantifica su discrepancia en este escenario. Para SI y TTR se mide concordancia entre plataformas. Una validación física requiere mediciones independientes. Los intervalos de los baches se basan en la posición X del chasis y cubren 38–62 m, 74–106 m y 116–168 m. El periodo de 2 ms es tiempo simulado. El primer paso de Chrono puede elevar el máximo de latencia.

Para completar la interpretación, comparte las dos carpetas o avisa cuando estén disponibles en el directorio compartido.
