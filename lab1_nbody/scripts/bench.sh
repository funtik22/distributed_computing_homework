#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="$ROOT/program"
GEN="$ROOT/scripts/gen_input.sh"
RUNS="${RUNS:-5}"
NBODIES_LIST="${NBODIES_LIST:-500 1000 2000}"
NTHREADS_LIST="${NTHREADS_LIST:-1 2 4 8 16}"
T_END="${T_END:-1.0}"
DT="${DT:-0.01}"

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
    local input="$1" p="$2" line
    line="$(cd "$WORKDIR" && "$BIN" "$p" "$T_END" "$input" "$DT" 2>&1 >/dev/null)"
    echo "$line" | sed -E 's/.*compute_time=([0-9.]+) io_time=([0-9.]+).*/\1 \2/'
}

for n in $NBODIES_LIST; do
    input="$WORKDIR/input_$n.txt"
    "$GEN" "$n" 1 > "$input"
    echo "## N = $n тел, t_end = $T_END, dt = $DT (по $RUNS запускам)"
    echo
    echo "| nthreads | min, s | mean, s | S = T1/Tp | E = S/p | mean io_time, s |"
    echo "|---:|---:|---:|---:|---:|---:|"
    t1=""
    for p in $NTHREADS_LIST; do
        samples=""
        for _ in $(seq "$RUNS"); do
            samples+="$(run_once "$input" "$p")"$'\n'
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
