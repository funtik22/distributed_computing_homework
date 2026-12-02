#!/usr/bin/env python3
import argparse
import csv
import math
from pathlib import Path
import random
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
FIELDS = (
    "distribution", "n", "requested_threads", "threads", "repeat",
    "time_s", "sort_s", "hull_s",
)


def generate(path, distribution, count, seed):
    rng = random.Random(seed)
    with path.open("w", encoding="ascii") as output:
        output.write(f"{count}\n")
        if distribution == "square":
            seen = set()
            while len(seen) < count:
                point = (rng.random(), rng.random())
                if point not in seen:
                    seen.add(point)
                    output.write(f"{point[0]:.17g} {point[1]:.17g}\n")
        else:
            order = list(range(count))
            rng.shuffle(order)
            for index in order:
                angle = math.tau * index / count
                output.write(f"{math.cos(angle):.17g} {math.sin(angle):.17g}\n")


def measure(binary, path, requested):
    with path.open("rb") as points:
        run = subprocess.run(
            [str(binary), str(requested)], stdin=points, stdout=subprocess.DEVNULL,
            stderr=subprocess.PIPE, text=True,
        )
    if run.returncode != 0:
        raise RuntimeError(f"{binary} {requested}: {run.stderr.strip()}")
    metrics = dict(field.split("=", 1) for field in run.stderr.split())
    return metrics["threads"], metrics["time"], metrics["sort"], metrics["hull"]


def main():
    parser = argparse.ArgumentParser(
        description="Measure the same input with sequential recursion and OpenMP tasks."
    )
    parser.add_argument("--binary", type=Path, default=ROOT / "convex_hull")
    parser.add_argument("--output", type=Path, default=ROOT / "results/bench.csv")
    parser.add_argument("--sizes", nargs="+", type=int, default=[50000, 250000, 1000000])
    parser.add_argument("--threads", nargs="+", type=int, default=[1, 2, 4, 8])
    parser.add_argument("--repeats", type=int, default=3)
    parser.add_argument("--seed", type=int, default=42)
    args = parser.parse_args()
    if any(n <= 0 or n > 100_000_000 for n in args.sizes):
        parser.error("sizes must be between 1 and 100000000")
    if args.repeats < 1 or 1 not in args.threads or any(p < 1 for p in args.threads):
        parser.error("use positive repeats and thread counts, including 1")
    if len(set(args.threads)) != len(args.threads) or len(set(args.sizes)) != len(args.sizes):
        parser.error("sizes and thread counts must be distinct")

    args.output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "points.txt"
        with args.output.open("w", newline="", encoding="ascii") as stream:
            writer = csv.writer(stream, lineterminator="\n")
            writer.writerow(FIELDS)
            for distribution in ("square", "circle"):
                for count in args.sizes:
                    generate(path, distribution, count, args.seed)
                    for repeat in range(args.repeats):
                        offset = repeat % len(args.threads)
                        order = args.threads[offset:] + args.threads[:offset]
                        for requested in order:
                            actual, elapsed, sort, hull = measure(
                                args.binary.resolve(), path, requested
                            )
                            writer.writerow((distribution, count, requested, actual,
                                             repeat + 1, elapsed, sort, hull))
                    stream.flush()
                    print(f"{distribution}: n={count}", flush=True)


if __name__ == "__main__":
    main()
