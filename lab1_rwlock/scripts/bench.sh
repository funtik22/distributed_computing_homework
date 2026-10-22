#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="$ROOT/program"
RUNS="${RUNS:-5}"
INITIAL_KEYS="${INITIAL_KEYS:-1000}"
TOTAL_OPS="${TOTAL_OPS:-200000}"
NTHREADS_LIST="${NTHREADS_LIST:-1 2 4 8 16}"

if [[ ! -x "$BIN" ]]; then
    echo "binary $BIN not found, run make first" >&2
    exit 1
fi

run_once() {
    local impl="$1" p="$2" sf="$3" ifr="$4" line check
    line="$("$BIN" "$impl" "$p" "$INITIAL_KEYS" "$TOTAL_OPS" "$sf" "$ifr" 2>&1 >/dev/null)"
    check="$(echo "$line" | sed -E 's/.*check=([a-z]+).*/\1/')"
    if [[ "$check" != "ok" ]]; then
        echo "check failed: $line" >&2
        exit 1
    fi
    echo "$line" | sed -E 's/.*time=([0-9.]+).*/\1/'
}

collect() {
    local impl="$1" p="$2" sf="$3" ifr="$4" samples=""
    for _ in $(seq "$RUNS"); do
        samples+="$(run_once "$impl" "$p" "$sf" "$ifr")"$'\n'
    done
    echo -n "$samples" | awk 'NR == 1 || $1 < min { min = $1 } { sum += $1 } END { printf "%.6f %.6f\n", min, sum / NR }'
}

echo "## Платформа"
echo '```'
lscpu | grep -E 'Model name|Architecture|^CPU\(s\)|Thread\(s\) per core|Core\(s\) per socket|Socket\(s\)|L1d|L2|L3' || true
gcc --version | head -n 1
echo '```'
echo

SETS=("0.99 0.005 0.005" "0.8 0.1 0.1" "0.5 0.25 0.25")

for set in "${SETS[@]}"; do
    read -r sf ifr df <<< "$set"
    echo "## поиск / вставка / удаление = $sf / $ifr / $df (initial=$INITIAL_KEYS, ops=$TOTAL_OPS, по $RUNS запускам)"
    echo
    echo "| nthreads | pthread min, s | pthread mean, s | my min, s | my mean, s | my / pthread |"
    echo "|---:|---:|---:|---:|---:|---:|"
    for p in $NTHREADS_LIST; do
        read -r pmin pmean < <(collect pthread "$p" "$sf" "$ifr")
        read -r mymin mymean < <(collect my "$p" "$sf" "$ifr")
        awk -v p="$p" -v pmin="$pmin" -v pmean="$pmean" -v mymin="$mymin" -v mymean="$mymean" 'BEGIN {
            printf "| %d | %.6f | %.6f | %.6f | %.6f | %.2f |\n", p, pmin, pmean, mymin, mymean, mymin / pmin
        }'
    done
    echo
done
