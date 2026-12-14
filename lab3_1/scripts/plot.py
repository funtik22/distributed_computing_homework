#!/usr/bin/env python3

import argparse
import csv
from collections import defaultdict
from pathlib import Path
from statistics import median

import matplotlib

matplotlib.use("Agg")

from matplotlib import pyplot as plt
from matplotlib.ticker import FormatStrFormatter, LogLocator, NullFormatter


MODES = {
    "rows": ("#146c94", "o"),
    "cols": ("#b04b13", "s"),
    "blocks": ("#6f408d", "^"),
}
METRICS = (
    ("time", "Время, мс", "seconds"),
    ("speedup", "Ускорение S", "speedup"),
    ("efficiency", "Эффективность E", "efficiency"),
)


def summarize(path):
    samples = defaultdict(list)
    with path.open(newline="") as stream:
        for record in csv.DictReader(stream):
            m, n, p = (int(record[key]) for key in ("m", "n", "processes"))
            samples[m, n, record["mode"], p].append(float(record["seconds"]))

    summaries = []
    sizes = sorted({(m, n) for m, n, _, _ in samples})
    if not sizes:
        raise ValueError(f"{path}: нет замеров")
    for m, n in sizes:
        baseline = median(samples[m, n, "seq", 1])
        for mode in MODES:
            counts = sorted(p for sm, sn, name, p in samples
                            if (sm, sn, name) == (m, n, mode))
            for p in counts:
                elapsed = median(samples[m, n, mode, p])
                speedup = baseline / elapsed
                summaries.append(dict(
                    m=m, n=n, mode=mode, processes=p, seq_seconds=baseline,
                    seconds=elapsed, speedup=speedup, efficiency=speedup / p,
                ))
    return summaries


def write_summary(path, summaries):
    with path.open("w", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(summaries[0]))
        writer.writeheader()
        writer.writerows(summaries)


def plot_metric(output, summaries, filename, ylabel, field):
    sizes = sorted({(row["m"], row["n"]) for row in summaries})
    fig, axes = plt.subplots(1, len(sizes), figsize=(4.3 * len(sizes), 4.3),
                             squeeze=False, sharey=field != "seconds")
    axes = axes[0]
    for ax, (m, n) in zip(axes, sizes):
        data = [row for row in summaries if (row["m"], row["n"]) == (m, n)]
        counts = sorted({row["processes"] for row in data})
        if field == "seconds":
            ax.axhline(data[0]["seq_seconds"] * 1000, color="#666666",
                       linestyle="--", label="seq")
        elif field == "speedup":
            ax.plot(counts, counts, color="#666666", linestyle="--", label="S = p")
        else:
            ax.axhline(1, color="#666666", linestyle="--", label="E = 1")
        for mode, (color, marker) in MODES.items():
            series = [row for row in data if row["mode"] == mode]
            values = [row[field] for row in series]
            if field == "seconds":
                values = [seconds * 1000 for seconds in values]
            ax.plot([row["processes"] for row in series], values,
                    color=color, marker=marker, linewidth=1.8, label=mode)
        ax.set_title(f"{m} × {n}")
        ax.set_xlabel("Число процессов p")
        ax.set_xticks(counts)
        ax.set_yscale("log")
        ax.yaxis.set_major_locator(LogLocator(base=10, subs=(1, 2, 5)))
        ax.yaxis.set_major_formatter(FormatStrFormatter("%g"))
        ax.yaxis.set_minor_formatter(NullFormatter())
        ax.grid(axis="y", which="both", alpha=0.25)

    axes[0].set_ylabel(ylabel + " (лог. шкала)")
    handles, labels = axes[0].get_legend_handles_labels()
    fig.legend(handles, labels, loc="upper center", ncols=len(labels), frameon=False)
    fig.tight_layout(rect=(0, 0, 1, 0.9))
    fig.savefig(output / f"{filename}.png", dpi=160)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(
        description="Build the median table and plots from the CSV written by bench.sh.",
    )
    parser.add_argument("input", nargs="?", type=Path, default=Path("results/bench.csv"))
    parser.add_argument("output", nargs="?", type=Path, default=Path("results"))
    args = parser.parse_args()
    summaries = summarize(args.input)
    args.output.mkdir(parents=True, exist_ok=True)
    write_summary(args.output / "summary.csv", summaries)
    for filename, ylabel, field in METRICS:
        plot_metric(args.output, summaries, filename, ylabel, field)


if __name__ == "__main__":
    main()
