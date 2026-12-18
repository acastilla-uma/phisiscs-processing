---
name: banana-pi-physics
description: Edita physics-processing en el servidor que comparte archivos con la Banana Pi y prepara los comandos que el usuario ejecuta en la placa. Úsala para cambios, compilación, simulación con Project Chrono, diagnóstico y perfilado de este proyecto.
---

# Trabajar con la Banana Pi

Codex está instalado en un servidor. La carpeta `/users/acastilla/physics-processing` está compartida con la Banana Pi. Lee y edita los archivos compartidos con las herramientas de archivos. Toda ejecución de comandos del proyecto corresponde al usuario en la Banana Pi. No uses la terminal del servidor, SSH, emulación, tareas remotas ni otros ejecutores para compilar, probar, perfilar o consultar el estado de la placa.

## Contexto del dispositivo

Consulta [BANANA_PI_ENTORNO.md](../../../BANANA_PI_ENTORNO.md) cuando el hardware, el sistema, las herramientas o las rutas condicionen la tarea. Usa la captura más reciente y deja como pendientes los datos que la placa todavía deba confirmar.

- El árbol de dispositivos registra `spacemit k1-x deb1 board` y `spacemit,k1-x`. La CPU es SpacemiT X60, `riscv64`, con ocho CPU lógicas en línea y hasta 1,6 GHz.
- La captura registra Bianbu 3.0.1, Linux 6.6.63, glibc 2.41, 15 GiB de RAM visibles y sin swap. La raíz ext4 reside en MMC y el proyecto está en el directorio de usuario compartido.
- La placa tiene GCC 14.2.0, CMake 3.31.6, GNU Make 4.4.1 y perf 6.14.0. Ninja no estaba instalado. La configuración de `build/` registra `RelWithDebInfo`, frame pointers y `Chrono_DIR=/users/acastilla/chrono/build/cmake`. La caché de `build-banana/` registra `Chrono_DIR-NOTFOUND`.
- Lee el [README del proyecto](../../../README.md) para las opciones de CMake, los datos de Chrono y las entradas de la simulación.

## Pautas de trabajo

1. Revisa y modifica los archivos compartidos. Usa el código y los artefactos disponibles para las comprobaciones estáticas.
2. Cuando haga falta una comprobación en la Banana Pi, da al usuario un bloque Bash listo para copiar. Indica el directorio con `cd /users/acastilla/physics-processing || exit 1` cuando el comando dependa del proyecto. Explica brevemente qué comprueba y qué salida necesitas.
3. Usa `&&` entre etapas dependientes para evitar ejecutar un binario anterior si falla la compilación. Si guardas un log con `tee`, conserva el código de salida del comando con `pipefail`. Para salida extensa, incluye en el comando una ruta de log dentro de la carpeta compartida y lee el archivo cuando el usuario avise que terminó.
4. Indica qué comprobaciones quedan pendientes en la placa. Cuando el usuario envíe resultados, interprétalos, aplica los cambios que correspondan y prepara el siguiente comando si hace falta.
