#!/usr/bin/env python3
import argparse
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np


def read_points(path):
    with path.open(encoding="ascii") as stream:
        count = int(stream.readline())
        points = np.loadtxt(stream, ndmin=2)
    if points.shape != (count, 2):
        raise ValueError(f"{path}: expected {count} coordinate pairs")
    return points


def main():
    parser = argparse.ArgumentParser(
        description="Overlay the computed hull on the input points."
    )
    parser.add_argument("input", type=Path)
    parser.add_argument("hull", type=Path)
    parser.add_argument("--save", type=Path, help="save the graph instead of showing it")
    args = parser.parse_args()
    points = read_points(args.input)
    hull = read_points(args.hull)

    fig, ax = plt.subplots(figsize=(7, 5), layout="constrained")
    ax.scatter(*points.T, s=22, color="#234f73", label="Исходные точки")
    outline = np.vstack((hull, hull[0])) if len(hull) > 2 else hull
    ax.plot(*outline.T, "o-", color="#b34228", linewidth=1.6, markersize=4,
            label="Выпуклая оболочка")
    ax.set(xlabel="x", ylabel="y", aspect="equal")
    ax.grid(alpha=0.25)
    ax.legend()

    if args.save:
        fig.savefig(args.save, dpi=160)
    else:
        plt.show()


if __name__ == "__main__":
    main()
