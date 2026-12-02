#!/usr/bin/env python3
import argparse
import csv
from collections import defaultdict
from pathlib import Path

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt


def main():
    root = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description="Построить графики по результатам bench.sh")
    parser.add_argument("csv", type=Path, nargs="?", default=root / "results/bench.csv")
    parser.add_argument("output", type=Path, nargs="?", default=root / "results/scaling.png")
    args = parser.parse_args()

    samples = defaultdict(list)
    with args.csv.open(newline="") as source:
        for row in csv.DictReader(source):
            samples[int(row["npoints"])].append(row)

    fig, axes = plt.subplots(1, 3, figsize=(14, 4.5), layout="constrained")
    time_ax, speedup_ax, efficiency_ax = axes
    threads = sorted({int(row["nthreads"]) for rows in samples.values() for row in rows})
    for npoints, rows in sorted(samples.items()):
        rows.sort(key=lambda row: int(row["nthreads"]))
        p = [int(row["nthreads"]) for row in rows]
        label = f"N = {npoints:,}".replace(",", " ")
        line, = time_ax.plot(p, [float(row["t_par_s"]) * 1000 for row in rows],
                             "o-", label=label)
        time_ax.plot(p, [float(row["t_seq_s"]) * 1000 for row in rows],
                     "--", color=line.get_color())
        speedup_ax.plot(p, [float(row["speedup"]) for row in rows], "o-", label=label)
        efficiency_ax.plot(p, [float(row["efficiency"]) for row in rows], "o-", label=label)

    time_ax.set_title("Время (сплошная — OpenMP, пунктир — seq)")
    time_ax.set_ylabel("Время, мс")
    time_ax.set_yscale("log")
    speedup_ax.set_title("Ускорение")
    speedup_ax.set_ylabel("S")
    efficiency_ax.set_title("Эффективность")
    efficiency_ax.set_ylabel("E")
    for ax in axes:
        ax.set_xlabel("Число потоков p")
        ax.set_xticks(threads)
        ax.grid(alpha=0.25)

    time_ax.legend()
    fig.savefig(args.output, dpi=160)


if __name__ == "__main__":
    main()
