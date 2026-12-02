#!/usr/bin/env python3
import argparse
import csv
from collections import defaultdict
from pathlib import Path

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt


def read_rows(path):
    with path.open(newline="") as source:
        return list(csv.DictReader(source))


def plot_accuracy(rows, output):
    groups = defaultdict(list)
    for row in rows:
        groups[row["generator"], row["seed"]].append(
            (int(row["npoints"]), float(row["abs_error"]))
        )

    fig, ax = plt.subplots(figsize=(8, 5), layout="constrained")
    for (generator, seed), samples in sorted(groups.items()):
        n, error = zip(*sorted(samples))
        label = f"MCG59, seed = {seed}" if seed else "Соболь"
        ax.loglog(n, error, "o-", label=label)
    ax.set(xlabel="Размер выборки N", ylabel="Абсолютная ошибка цены")
    ax.grid(which="both", alpha=0.25)
    ax.legend()
    fig.savefig(output, dpi=160)
    plt.close(fig)


def plot_scaling(rows, output):
    groups = defaultdict(list)
    for row in rows:
        groups[row["generator"], int(row["npoints"])].append(row)

    fig, axes = plt.subplots(2, 3, figsize=(13, 7.5), layout="constrained")
    for (generator, name), (time_ax, speed_ax, efficiency_ax) in zip(
        (("mcg59", "MCG59"), ("sobol", "Соболь")), axes
    ):
        threads = set()
        for (kind, n), samples in sorted(groups.items()):
            if kind != generator:
                continue
            samples.sort(key=lambda row: int(row["threads"]))
            p = [int(row["threads"]) for row in samples]
            threads.update(p)
            label = f"N = {n:,}".replace(",", " ")
            line, = time_ax.plot(
                p, [1000 * float(row["t_par_s"]) for row in samples], "o-", label=label
            )
            time_ax.axhline(1000 * float(samples[0]["t_seq_s"]),
                            linestyle="--", color=line.get_color(), alpha=0.7)
            speed_ax.plot(p, [float(row["speedup"]) for row in samples], "o-")
            efficiency_ax.plot(p, [float(row["efficiency"]) for row in samples], "o-")

        time_ax.set(title=f"{name} · время", ylabel="Миллисекунды", yscale="log")
        speed_ax.set(title=f"{name} · ускорение", ylabel="S")
        efficiency_ax.set(title=f"{name} · эффективность", ylabel="E")
        for ax in (time_ax, speed_ax, efficiency_ax):
            ax.set(xlabel="Фактическое число потоков p", xticks=sorted(threads))
            ax.grid(alpha=0.25)
        time_ax.legend(title="Пунктир: последовательное время")

    fig.savefig(output, dpi=160)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description="Построить графики по данным bench.sh")
    parser.add_argument("directory", type=Path, nargs="?",
                        default=Path(__file__).resolve().parents[1] / "results")
    directory = parser.parse_args().directory
    plot_accuracy(read_rows(directory / "accuracy.csv"), directory / "accuracy.png")
    plot_scaling(read_rows(directory / "scaling.csv"), directory / "scaling.png")


if __name__ == "__main__":
    main()
