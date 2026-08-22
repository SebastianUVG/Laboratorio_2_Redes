#!/usr/bin/env python3

from __future__ import annotations

import argparse
import csv
from collections import defaultdict
from pathlib import Path

import matplotlib.pyplot as plt

REPO = Path(__file__).resolve().parents[1]
ALGORITHMS = ("H", "F8", "F16", "F32")
LABELS = {
    "H": "Hamming",
    "F8": "Fletcher-8",
    "F16": "Fletcher-16",
    "F32": "Fletcher-32",
}


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Gráficas a partir del CSV experimental")
    parser.add_argument(
        "--input",
        default=str(REPO / "results" / "experiment_results.csv"),
    )
    parser.add_argument(
        "--output-dir",
        default=str(REPO / "results" / "plots"),
    )
    return parser.parse_args()


def to_bool(value: str) -> bool:
    return str(value).strip().lower() in {"1", "true", "yes"}


def load_rows(path: Path) -> list[dict]:
    with path.open(encoding="utf-8", newline="") as handle:
        reader = csv.DictReader(handle)
        rows = []
        for raw in reader:
            rows.append(
                {
                    "algorithm": raw["algorithm"],
                    "messageChars": int(raw["messageChars"]),
                    "errorProbability": float(raw["errorProbability"]),
                    "overheadRatio": float(raw["overheadRatio"]),
                    "bitsChanged": int(raw["bitsChanged"]),
                    "errorDetected": to_bool(raw["errorDetected"]),
                    "corrected": to_bool(raw["corrected"]),
                    "messageRecoveredExactly": to_bool(raw["messageRecoveredExactly"]),
                    "undetectedCorruption": to_bool(raw["undetectedCorruption"]),
                }
            )
        return rows


def mean(values: list[float]) -> float:
    return sum(values) / len(values) if values else 0.0


def style_axes(axis, xlabel: str, ylabel: str, title: str) -> None:
    axis.set_xlabel(xlabel)
    axis.set_ylabel(ylabel)
    axis.set_title(title)
    axis.grid(True, linestyle="--", alpha=0.4)
    axis.legend()


def save(fig, path: Path) -> None:
    fig.tight_layout()
    fig.savefig(path, dpi=150)
    plt.close(fig)


def plot_delivery_vs_probability(rows: list[dict], output_dir: Path) -> None:
    fig, axis = plt.subplots(figsize=(9, 5.5))
    for algorithm in ALGORITHMS:
        grouped = defaultdict(list)
        for row in rows:
            if row["algorithm"] == algorithm:
                grouped[row["errorProbability"]].append(
                    float(row["messageRecoveredExactly"])
                )
        xs = sorted(grouped)
        ys = [mean(grouped[x]) for x in xs]
        axis.plot(xs, ys, marker="o", label=LABELS[algorithm])
    style_axes(
        axis,
        "Probabilidad de error por bit",
        "Tasa de entrega correcta",
        "Entrega correcta vs probabilidad de error",
    )
    save(fig, output_dir / "correct_delivery_vs_error_probability.png")


def plot_detection_vs_probability(rows: list[dict], output_dir: Path) -> None:
    fig, axis = plt.subplots(figsize=(9, 5.5))
    for algorithm in ALGORITHMS:
        grouped = defaultdict(list)
        for row in rows:
            if row["algorithm"] == algorithm and row["bitsChanged"] > 0:
                grouped[row["errorProbability"]].append(float(row["errorDetected"]))
        xs = sorted(grouped)
        if not xs:
            continue
        ys = [mean(grouped[x]) for x in xs]
        axis.plot(xs, ys, marker="o", label=LABELS[algorithm])
    style_axes(
        axis,
        "Probabilidad de error por bit",
        "Tasa de detección dado al menos un bit alterado",
        "Detección vs probabilidad de error",
    )
    save(fig, output_dir / "detection_rate_vs_error_probability.png")


def plot_delivery_vs_length(rows: list[dict], output_dir: Path, probability: float) -> None:
    fig, axis = plt.subplots(figsize=(9, 5.5))
    for algorithm in ALGORITHMS:
        grouped = defaultdict(list)
        for row in rows:
            if row["algorithm"] == algorithm and abs(row["errorProbability"] - probability) < 1e-12:
                grouped[row["messageChars"]].append(float(row["messageRecoveredExactly"]))
        xs = sorted(grouped)
        ys = [mean(grouped[x]) for x in xs]
        axis.plot(xs, ys, marker="o", label=LABELS[algorithm])
    axis.set_xscale("log", base=2)
    style_axes(
        axis,
        "Longitud del mensaje (caracteres)",
        "Tasa de entrega correcta",
        f"Entrega correcta vs tamaño del mensaje (p = {probability})",
    )
    save(fig, output_dir / "correct_delivery_vs_message_length.png")


def plot_overhead_vs_length(rows: list[dict], output_dir: Path) -> None:
    fig, axis = plt.subplots(figsize=(9, 5.5))
    for algorithm in ALGORITHMS:
        grouped = defaultdict(list)
        for row in rows:
            if row["algorithm"] == algorithm:
                grouped[row["messageChars"]].append(row["overheadRatio"])
        xs = sorted(grouped)
        ys = [mean(grouped[x]) for x in xs]
        axis.plot(xs, ys, marker="o", label=LABELS[algorithm])
    axis.set_xscale("log", base=2)
    style_axes(
        axis,
        "Longitud del mensaje (caracteres)",
        "Overhead relativo (bits extra / bits de datos)",
        "Overhead vs tamaño del mensaje",
    )
    save(fig, output_dir / "overhead_vs_message_length.png")


def plot_undetected_vs_probability(rows: list[dict], output_dir: Path) -> None:
    fig, axis = plt.subplots(figsize=(9, 5.5))
    for algorithm in ALGORITHMS:
        grouped = defaultdict(list)
        for row in rows:
            if row["algorithm"] == algorithm:
                grouped[row["errorProbability"]].append(float(row["undetectedCorruption"]))
        xs = sorted(grouped)
        ys = [mean(grouped[x]) for x in xs]
        axis.plot(xs, ys, marker="o", label=LABELS[algorithm])
    style_axes(
        axis,
        "Probabilidad de error por bit",
        "Tasa de mensajes corruptos aceptados",
        "Corrupción aceptada vs probabilidad de error",
    )
    save(fig, output_dir / "accepted_corruption_vs_error_probability.png")


def main() -> int:
    args = parse_args()
    input_path = Path(args.input)
    output_dir = Path(args.output_dir)
    if not input_path.exists():
        print(f"Error: no existe {input_path}")
        return 1
    rows = load_rows(input_path)
    if not rows:
        print("Error: el CSV está vacío")
        return 1
    output_dir.mkdir(parents=True, exist_ok=True)
    plot_delivery_vs_probability(rows, output_dir)
    plot_detection_vs_probability(rows, output_dir)
    plot_delivery_vs_length(rows, output_dir, 0.01)
    plot_overhead_vs_length(rows, output_dir)
    plot_undetected_vs_probability(rows, output_dir)
    print(f"Gráficas escritas en {output_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
