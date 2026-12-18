"""Run and compare the three-bump benchmark using Python 3.8+."""
import argparse
import csv
import hashlib
import json
import math
import os
from pathlib import Path
import platform
import re
import statistics
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
STEP = 0.002
ZONES = (("Total", -math.inf, math.inf), ("Bache 1", 38, 62),
         ("Bache 2", 74, 106), ("Bache 3", 116, 168))
STAGES = ("IMU", "Stability estimator", "Chrono physics")
SIGNALS = ("x_m", "y_m", "speed_mps", "roll_reference_deg", "ax_mg", "ay_mg",
           "az_mg", "gx_mdps", "gy_mdps", "gz_mdps", "si_doback", "ltr_imu",
           "zmp_x_imu_m", "zmp_y_imu_m", "ttr_s", "ltr_reference",
           "cop_x_reference_m", "cop_y_reference_m")
REFERENCE = (("ltr_imu", "ltr_reference"), ("zmp_x_imu_m", "cop_x_reference_m"),
             ("zmp_y_imu_m", "cop_y_reference_m"))
SUMMARY = (r"^Samples: (\d+), simulated: ([\d.]+) s, wall: ([\d.]+) s, "
           r"furthest x: ([\d.]+) m\s*$")


def digest(path):
    checksum = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            checksum.update(chunk)
    return checksum.hexdigest()


def sources():
    files = [ROOT / "CMakeLists.txt", Path(__file__).resolve()]
    for directory in ("apps", "src", "include"):
        files.extend(p for p in (ROOT / directory).rglob("*") if p.suffix in (".cpp", ".hpp"))
    return {p.relative_to(ROOT).as_posix(): hashlib.sha256(
        p.read_bytes().replace(b"\r\n", b"\n")).hexdigest() for p in sorted(files)}


def simulate(binary, mesh, output, label, export=False):
    command = [str(binary), str(mesh)]
    if export:
        command.append(str(output / "trace.csv"))
    start = time.perf_counter()
    result = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            text=True, encoding="utf-8", errors="replace")
    process_s = time.perf_counter() - start
    log = output / (label + ".log")
    log.write_text(result.stdout, encoding="utf-8")
    summary = re.search(SUMMARY, result.stdout, re.MULTILINE)
    stop = re.search(r"^Stop: (.+)$", result.stdout, re.MULTILINE)
    if result.returncode not in (0, 2) or not summary or not stop:
        raise ValueError(f"{label} falló (código {result.returncode}). Consulta {log}")
    steps, simulated, wall, furthest = map(float, summary.groups())
    if not steps or simulated <= 0 or wall <= 0:
        raise ValueError(f"Tiempos o número de pasos inválidos en {log}")
    stages = {}
    for stage in STAGES:
        match = re.search(rf"^{stage}: mean=([\d.]+) us, p95=([\d.]+) us, max=([\d.]+) us",
                          result.stdout, re.MULTILINE)
        if not match:
            raise ValueError(f"Faltan tiempos de {stage} en {log}")
        stages[stage] = list(map(float, match.groups()))
    print(f"{label}: {int(steps)} pasos, {wall:g} s de bucle", flush=True)
    return dict(steps=int(steps), simulated_s=simulated, wall_s=wall,
                process_s=process_s, furthest_m=furthest, code=result.returncode,
                stop=stop.group(1), stages=stages)


def read_trace(path, steps):
    with path.open(newline="", encoding="utf-8") as stream:
        reader = csv.DictReader(stream)
        keys = ("time_s", "dt_us", "total_vertical_n", *SIGNALS)
        if not set(keys).issubset(reader.fieldnames or []):
            raise ValueError(f"Columnas incompletas en {path}")
        rows = [{key: float(row[key]) for key in keys} for row in reader]
    if len(rows) != steps or not rows:
        raise ValueError(f"Número de muestras inesperado en {path}")
    for index, row in enumerate(rows):
        if not math.isclose(row["time_s"], index * STEP, abs_tol=1e-8) or row["dt_us"] != 2000:
            raise ValueError(f"Rejilla temporal incorrecta en {path}, muestra {index}")
        if not all(math.isfinite(row[key]) for key in ("total_vertical_n", *SIGNALS[:-3])):
            raise ValueError(f"Señal no finita en {path}, muestra {index}")
        refs = [row[key] for key in SIGNALS[-3:]]
        valid = all(map(math.isfinite, refs)) if row["total_vertical_n"] > 50 else all(map(math.isnan, refs))
        if not valid:
            raise ValueError(f"Referencia de ruedas inválida en {path}, muestra {index}")
    return rows


def run(args):
    binary, mesh, output = (path.resolve() for path in (args.binary, args.mesh, args.output))
    if args.repeats < 3 or not binary.is_file() or not mesh.is_file():
        raise ValueError("Se necesitan al menos tres repeticiones, un binario y una malla existentes")
    output.mkdir(parents=True, exist_ok=False)
    metadata = dict(platform=args.target, system=platform.platform(), cpu=args.cpu,
                    cores=os.cpu_count(), toolchain=args.toolchain, chrono=args.chrono,
                    mesh_sha256=digest(mesh), sources=sources(), binary_sha256=digest(binary))
    metadata["warmup"] = simulate(binary, mesh, output, "calentamiento")
    metadata["runs"] = [simulate(binary, mesh, output, f"tiempos-{i + 1}")
                        for i in range(args.repeats)]
    metadata["capture"] = simulate(binary, mesh, output, "captura", export=True)
    read_trace(output / "trace.csv", metadata["capture"]["steps"])
    if digest(mesh) != metadata["mesh_sha256"] or digest(binary) != metadata["binary_sha256"] or sources() != metadata["sources"]:
        raise ValueError("Cambiaron las entradas durante el ensayo")
    metadata["trace_sha256"] = digest(output / "trace.csv")
    (output / "run.json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    print(f"Resultados completos en {output}", flush=True)


def number(value):
    return f"{value:.6g}"


def errors(pairs):
    delta = [a - b for a, b in pairs if math.isfinite(a) and math.isfinite(b)]
    if not delta:
        return "0 | — | — | — | —"
    return " | ".join(map(number, (len(delta), statistics.mean(delta),
                                  statistics.mean(map(abs, delta)),
                                  math.sqrt(statistics.mean(d * d for d in delta)),
                                  max(map(abs, delta)))))


def profile(runs):
    return " | ".join(map(number, (statistics.median(runs), min(runs), max(runs))))


def report(args):
    datasets = [json.loads((folder / "run.json").read_text(encoding="utf-8"))
                for folder in (args.banana, args.windows)]
    banana, windows = datasets
    if [meta["platform"] for meta in datasets] != ["Banana Pi", "Windows"]:
        raise ValueError("Indica primero la captura de Banana Pi y después la de Windows")
    for key in ("sources", "mesh_sha256", "chrono"):
        if banana[key] != windows[key]:
            raise ValueError(f"Las capturas difieren en {key}. Repite con las mismas entradas y revisión")
    for folder, meta in zip((args.banana, args.windows), datasets):
        if digest(folder / "trace.csv") != meta["trace_sha256"]:
            raise ValueError(f"El CSV no coincide con su huella en {folder}")
    traces = [read_trace(folder / "trace.csv", meta["capture"]["steps"])
              for folder, meta in zip((args.banana, args.windows), datasets)]
    aligned = list(zip(*traces))
    lines = ["# Informe comparativo de tres baches", "",
             f"- Chrono y datos declarados por el operador: {banana['chrono']}",
             f"- SHA-256 de la malla compartida: `{banana['mesh_sha256']}`",
             "- Las huellas de las fuentes coinciden entre las dos capturas.", "",
             "## Rendimiento sin exportación CSV", "",
             "Se descarta una ejecución de calentamiento. Se informa la mediana y el rango entre "
             "repeticiones. El tiempo de proceso incluye inicialización y salida. El tiempo de "
             "bucle incluye el primer avance de Chrono de cada proceso.", "",
             "| Plataforma | Métrica | Mediana | Mínimo | Máximo |",
             "| --- | --- | ---: | ---: | ---: |"]
    rates = []
    workloads = []
    for meta in datasets:
        target = meta["platform"]
        runs = meta["runs"]
        throughput = [r["steps"] / r["wall_s"] for r in runs]
        rates.append(statistics.median(throughput))
        workloads.extend((r["steps"], r["stop"], r["code"])
                         for r in [*runs, meta["capture"]])
        metrics = {"Proceso (s)": [r["process_s"] for r in runs],
                   "Bucle (s)": [r["wall_s"] for r in runs], "Pasos por segundo": throughput,
                   "Tiempo simulado / tiempo de bucle (×)": [r["simulated_s"] / r["wall_s"] for r in runs]}
        for stage in STAGES:
            for index, label in enumerate(("media", "p95", "máximo")):
                metrics[f"{stage}, {label} por paso (µs)"] = [r["stages"][stage][index] for r in runs]
        for label, values in metrics.items():
            lines.append(f"| {target} | {label} | {profile(values)} |")
    lines.extend(["", f"Razón de rendimiento Windows/Banana Pi en pasos/s: **{number(rates[1] / rates[0])}×**.",
                  "Un factor tiempo simulado/tiempo de bucle superior a 1 indica que el bucle "
                  "avanzó más rápido que el tiempo real en promedio. El p95 y el máximo muestran "
                  "la variación de latencia por etapa frente al periodo de 2 000 µs.", "",
                  "## Cobertura y entorno", ""])
    if len(set(workloads)) > 1:
        lines.extend(["Las ejecuciones difieren en duración, motivo de parada o código de salida. "
                      "La razón mide las cargas observadas y debe interpretarse junto con la cobertura.", ""])
    if any(code == 2 for _, _, code in workloads):
        lines.extend(["Al menos una ejecución terminó antes del inicio del tercer bache.", ""])
    for meta in datasets:
        capture = meta["capture"]
        lines.append(f"- **{meta['platform']}** · {meta['system']} · {meta['cpu']} · "
                     f"{meta['cores']} CPU lógicas · {meta['toolchain']} · {len(meta['runs'])} repeticiones. "
                     f"Captura de {capture['steps']} pasos, {capture['simulated_s']} s simulados, "
                     f"avance máximo {capture['furthest_m']} m. Parada: `{capture['stop']}`.")
    lines.extend(["", "## Concordancia numérica entre plataformas", "",
                  f"Se comparan **{len(aligned)} pasos comunes** a 2 ms, sin interpolar. "
                  "Para cada bache se usan los pasos en los que ambos chasis están dentro de su "
                  "intervalo longitudinal. Unidades según la columna del CSV. "
                  "El sesgo se calcula como Banana Pi menos Windows.", "",
                  "| Tramo | Señal | Pares válidos | Sesgo | MAE | RMSE | Máx. abs. |",
                  "| --- | --- | ---: | ---: | ---: | ---: | ---: |"])
    for zone, lower, upper in ZONES:
        subset = [(a, b) for a, b in aligned if lower <= a["x_m"] <= upper and lower <= b["x_m"] <= upper]
        for key in SIGNALS:
            lines.append(f"| {zone} | {key} | {errors((a[key], b[key]) for a, b in subset)} |")
    lines.extend(["", "## Error del estimador frente a las ruedas de Chrono", "",
                  "Se calcula estimación menos referencia dentro de cada captura. "
                  "Se usan los pasos con carga vertical total superior a 50 N. "
                  "El centro de presión de las ruedas sirve de referencia para ZMP. "
                  "SI y TTR tienen comparación entre plataformas en la tabla anterior. "
                  "La validez física requeriría datos independientes y la aceptación numérica "
                  "depende de tolerancias de la aplicación.", "",
                  "| Plataforma | Tramo | Muestras del tramo | Estimación / referencia | Pares válidos | Sesgo | MAE | RMSE | Máx. abs. |",
                  "| --- | --- | ---: | --- | ---: | ---: | ---: | ---: | ---: |"])
    for meta, rows in zip(datasets, traces):
        for zone, lower, upper in ZONES:
            subset = [row for row in rows if lower <= row["x_m"] <= upper]
            for estimated, reference in REFERENCE:
                stats = errors((row[estimated], row[reference]) for row in subset)
                lines.append(f"| {meta['platform']} | {zone} | {len(subset)} | {estimated} / {reference} | {stats} |")
    with args.output.open("x", encoding="utf-8") as stream:
        stream.write("\n".join(lines) + "\n")
    print(f"Informe generado en {args.output}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_subparsers(dest="mode", required=True)
    runner = modes.add_parser("run")
    runner.add_argument("target", choices=("Banana Pi", "Windows"))
    for name in ("binary", "mesh", "output"):
        runner.add_argument(name, type=Path)
    runner.add_argument("--chrono", required=True, help="Identificador común de revisión y datos de Chrono")
    runner.add_argument("--toolchain", required=True, help="Compilador, versión y configuración")
    runner.add_argument("--cpu", required=True, help="Modelo de procesador")
    runner.add_argument("--repeats", type=int, default=5)
    compare = modes.add_parser("report")
    for name in ("banana", "windows", "output"):
        compare.add_argument(name, type=Path)
    args = parser.parse_args()
    try:
        (run if args.mode == "run" else report)(args)
    except (OSError, ValueError, KeyError, TypeError) as error:
        print(f"Error: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
