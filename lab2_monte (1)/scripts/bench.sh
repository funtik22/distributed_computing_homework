#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="$ROOT/pi_mc"
RUNS="${RUNS:-7}"
read -r -a points_list <<< "${NPOINTS_LIST:-10000 1000000 10000000 100000000}"
read -r -a threads_list <<< "${NTHREADS_LIST:-1 2 4 6 8 12}"
export LC_ALL=C
export OMP_PLACES="${OMP_PLACES:-threads}"
export OMP_PROC_BIND="${OMP_PROC_BIND:-spread}"

if [[ ! -x "$BIN" ]]; then
    echo "binary $BIN not found, run make first" >&2
    exit 1
fi

if [[ ! "$RUNS" =~ ^[1-9][0-9]*$ ]]; then
    echo "RUNS must be a positive integer" >&2
    exit 1
fi

run_once() {
    local output
    output="$("$BIN" "$1" "$2")"
    awk -v requested="$1" '
        /^points=/ { split($3, threads, "=") }
        /^seq_hits=/ { split($3, seq, "=") }
        /^par_hits=/ { split($3, par, "=") }
        END {
            if (threads[2] != requested || seq[2] <= 0 || par[2] <= 0) {
                exit 1
            }
            print seq[2], par[2]
        }
    ' <<< "$output" || {
        printf 'Invalid timing or unexpected team size for p=%s, N=%s\n%s\n' \
            "$1" "$2" "$output" >&2
        return 1
    }
}

median() {
    sort -n | awk '
        { values[NR] = $1 }
        END {
            if (NR % 2) {
                printf "%.10f", values[(NR + 1) / 2]
            } else {
                printf "%.10f", (values[NR / 2] + values[NR / 2 + 1]) / 2
            }
        }
    '
}

echo 'npoints,nthreads,t_seq_s,t_par_s,speedup,efficiency'
for n in "${points_list[@]}"; do
    for p in "${threads_list[@]}"; do
        run_once "$p" "$n" > /dev/null
        seq_samples=()
        par_samples=()
        for ((i = 0; i < RUNS; ++i)); do
            sample="$(run_once "$p" "$n")"
            read -r seq_time par_time <<< "$sample"
            seq_samples+=("$seq_time")
            par_samples+=("$par_time")
        done

        t_seq="$(printf '%s\n' "${seq_samples[@]}" | median)"
        t_par="$(printf '%s\n' "${par_samples[@]}" | median)"
        awk -v n="$n" -v p="$p" -v seq="$t_seq" -v par="$t_par" 'BEGIN {
            speedup = seq / par
            printf "%d,%d,%.10f,%.10f,%.6f,%.6f\n", n, p, seq, par, speedup, speedup / p
        }'
    done
done
