#!/usr/bin/env python3

import argparse
import csv
from collections import defaultdict
from pathlib import Path
from statistics import median

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def read_runs(path):
    timings = defaultdict(list)
    solutions = {}
    with path.open(newline="") as stream:
        for row in csv.DictReader(stream):
            n, block, threads = (int(row[key]) for key in ("n", "block", "threads"))
            signature = (int(row["iterations"]), float(row["max_delta"]))
            if solutions.setdefault(n, signature) != signature:
                raise ValueError(f"Different convergence results for N={n}")
            key = (row["study"], n, block, row["mode"], threads)
            timings[key].append(float(row["seconds"]))
    return {key: median(samples) for key, samples in timings.items()}


def plot_scaling(timings, output):
    baseline = {}
    parallel = defaultdict(list)
    for (study, n, _, mode, threads), seconds in timings.items():
        if study == "scaling":
            if mode == "seq":
                baseline[n] = seconds
            else:
                parallel[n].append((threads, seconds))

    fig, axes = plt.subplots(1, 3, figsize=(13, 4), layout="constrained")
    for n, points in sorted(parallel.items()):
        threads, seconds = zip(*sorted(points))
        speedup = [baseline[n] / elapsed for elapsed in seconds]
        efficiency = [speed / p for p, speed in zip(threads, speedup)]

        line, = axes[0].plot(threads, seconds, "o-", label=f"N = {n}")
        axes[0].axhline(baseline[n], color=line.get_color(), linestyle=":", alpha=0.8)
        axes[1].plot(threads, speedup, "o-", label=f"N = {n}")
        axes[2].plot(threads, efficiency, "o-", label=f"N = {n}")

    thread_ticks = sorted({p for points in parallel.values() for p, _ in points})
    for ax, label in zip(axes, ("Время, с", "Ускорение S", "Эффективность E")):
        ax.set(xlabel="Фактическое число потоков", ylabel=label, xticks=thread_ticks)
        ax.grid(alpha=0.3)
    axes[0].set_yscale("log")
    axes[1].axhline(1, color="gray", linestyle=":")
    axes[2].axhline(1, color="gray", linestyle=":")
    fig.legend(*axes[0].get_legend_handles_labels(), loc="outside upper center", ncols=3)
    fig.savefig(output / "scaling.png", dpi=160)
    plt.close(fig)


def plot_blocks(timings, output):
    groups = defaultdict(list)
    for (study, n, block, _, threads), seconds in timings.items():
        if study == "blocks":
            groups[n, threads].append((block, seconds))

    fig, ax = plt.subplots(figsize=(7, 4), layout="constrained")
    ticks = set()
    for (n, threads), points in sorted(groups.items()):
        blocks, seconds = zip(*sorted(points))
        ticks.update(blocks)
        ax.plot(blocks, seconds, "o-", label=f"N = {n}, p = {threads}")

    ax.set(xlabel="Сторона блока, узлы", ylabel="Время, с", xticks=sorted(ticks))
    ax.grid(alpha=0.3)
    ax.legend()
    fig.savefig(output / "blocks.png", dpi=160)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description="Build plots from bench.sh runs.")
    parser.add_argument("csv", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    timings = read_runs(args.csv)
    args.output.mkdir(parents=True, exist_ok=True)
    plot_scaling(timings, args.output)
    plot_blocks(timings, args.output)


if __name__ == "__main__":
    main()
