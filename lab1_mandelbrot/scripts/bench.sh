#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="$ROOT/program"
RUNS="${RUNS:-5}"
NPOINTS_LIST="${NPOINTS_LIST:-100000 1000000 10000000}"
NTHREADS_LIST="${NTHREADS_LIST:-1 2 4 8 16}"

if [[ ! -x "$BIN" ]]; then
    echo "binary $BIN not found, run make first" >&2
    exit 1
fi

WORKDIR="$(mktemp -d)"
trap 'rm -rf "$WORKDIR"' EXIT

echo "## Платформа"
echo '```'
lscpu | grep -E 'Model name|Architecture|^CPU\(s\)|Thread\(s\) per core|Core\(s\) per socket|Socket\(s\)|L1d|L2|L3' || true
gcc --version | head -n 1
echo '```'
echo

run_once() {
    local p="$1" n="$2" line
    line="$(cd "$WORKDIR" && "$BIN" "$p" "$n" 2>&1 >/dev/null)"
    echo "$line" | sed -E 's/.*compute_time=([0-9.]+) io_time=([0-9.]+).*/\1 \2/'
}

for n in $NPOINTS_LIST; do
    echo "## npoints = $n (по $RUNS запускам, T_serial = время на 1 потоке)"
    echo
    echo "| nthreads | min, s | mean, s | ускорение S = T1/Tp | эффективность E = S/p | mean io_time, s |"
    echo "|---:|---:|---:|---:|---:|---:|"
    t1=""
    for p in $NTHREADS_LIST; do
        samples=""
        for _ in $(seq "$RUNS"); do
            samples+="$(run_once "$p" "$n")"$'\n'
        done
        read -r tmin tmean iomean < <(echo -n "$samples" | awk '
            NR == 1 || $1 < min { min = $1 }
            { sum += $1; io += $2 }
            END { printf "%.6f %.6f %.6f\n", min, sum / NR, io / NR }')
        [[ -z "$t1" ]] && t1="$tmin"
        awk -v p="$p" -v tmin="$tmin" -v tmean="$tmean" -v t1="$t1" -v io="$iomean" 'BEGIN {
            s = t1 / tmin
            printf "| %d | %.6f | %.6f | %.2f | %.2f | %.6f |\n", p, tmin, tmean, s, s / p, io
        }'
    done
    echo
done
