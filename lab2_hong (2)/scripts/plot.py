#!/usr/bin/env python3
import argparse
from collections import defaultdict
import csv
from pathlib import Path
from statistics import median

import matplotlib.pyplot as plt


def main():
    parser = argparse.ArgumentParser(
        description="Plot median total time, speedup and efficiency from the benchmark CSV."
    )
    parser.add_argument("csv", type=Path)
    parser.add_argument("--save", type=Path, default=Path("results/scaling.png"))
    args = parser.parse_args()

    samples = defaultdict(list)
    baseline = defaultdict(list)
    with args.csv.open(newline="", encoding="ascii") as stream:
        for row in csv.DictReader(stream):
            dataset = (row["distribution"], int(row["n"]))
            actual = int(row["threads"])
            elapsed = float(row["time_s"])
            if int(row["requested_threads"]) == 1:
                baseline[dataset].append(elapsed)
            else:
                samples[(*dataset, actual)].append(elapsed)

    distributions = {"square": "Квадрат", "circle": "Окружность"}
    fig, axes = plt.subplots(len(distributions), 3, figsize=(12, 7), layout="constrained")
    for row_axes, (distribution, label) in zip(axes, distributions.items()):
        for kind, count in sorted(baseline):
            if kind != distribution:
                continue
            sequential = median(baseline[(kind, count)])
            series = {1: sequential}
            series.update({p: median(values) for (d, n, p), values in samples.items()
                           if (d, n) == (kind, count) and p > 1})
            threads = sorted(series)
            times = [series[p] for p in threads]
            speedup = [sequential / t for t in times]
            efficiency = [s / p for s, p in zip(speedup, threads)]
            for ax, values in zip(row_axes, (times, speedup, efficiency)):
                ax.plot(threads, values, "o-", label=f"N = {count:,}".replace(",", " "))

        row_axes[0].set_ylabel(label)
        row_axes[0].legend()
        for ax, title in zip(row_axes, ("Время, с", "Ускорение", "Эффективность")):
            ax.set(title=title, xlabel="Фактическое число потоков")
            ax.set_xticks(sorted({1, *(key[2] for key in samples if key[0] == distribution)}))
            ax.grid(alpha=0.3)

    args.save.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.save, dpi=160)


if __name__ == "__main__":
    main()
