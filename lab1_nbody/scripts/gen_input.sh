#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 2 ]]; then
    echo "usage: $0 n seed" >&2
    exit 1
fi

n="$1"
seed="$2"

awk -v n="$n" -v seed="$seed" 'BEGIN {
    srand(seed)
    print n
    for (i = 0; i < n; i++) {
        mass = 1e9 + rand() * 9e9
        x = -100 + rand() * 200
        y = -100 + rand() * 200
        z = -100 + rand() * 200
        vx = -0.1 + rand() * 0.2
        vy = -0.1 + rand() * 0.2
        vz = -0.1 + rand() * 0.2
        printf "%.17g %.17g %.17g %.17g %.17g %.17g %.17g\n", mass, x, y, z, vx, vy, vz
    }
}'
