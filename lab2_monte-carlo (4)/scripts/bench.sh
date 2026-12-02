#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="$ROOT/option_price"
OUT="${1:-$ROOT/results}"
RUNS="${RUNS:-7}"
read -r -a accuracy_sizes <<< "${ACCURACY_SIZES:-1024 4096 16384 65536 262144 1048576}"
read -r -a scaling_sizes <<< "${SCALING_SIZES:-10000 1000000 10000000}"
read -r -a teams <<< "${THREADS_LIST:-1 2 4 6 8 12}"
read -r -a seeds <<< "${SEEDS:-12345 987654321 12345678901234567 32198765432198765}"
option=(100 100 1 0.05 0.2)

export LC_ALL=C
export OMP_PLACES="${OMP_PLACES:-cores}"
export OMP_PROC_BIND="${OMP_PROC_BIND:-spread}"

if [[ ! -x "$BIN" || ! "$RUNS" =~ ^[1-9][0-9]*$ ]]; then
    echo "Build option_price with make and set RUNS to a positive integer." >&2
    exit 1
fi

run_once() {
    local output
    output="$("$BIN" "${option[@]}" "$@")" || return 1
    awk '
        {
            for (i = 1; i <= NF; ++i) {
                split($i, field, "=")
                value[field[1]] = field[2]
            }
        }
        END {
            if (value["threads"] < 1 || value["time_s"] <= 0 ||
                !("abs_error" in value)) {
                exit 1
            }
            print value["threads"], value["time_s"], value["analytical"],
                  value["estimate"], value["abs_error"]
        }
    ' <<< "$output"
}

median() {
    sort -n | awk '
        { values[NR] = $1 }
        END {
            lo = values[int((NR + 1) / 2)]
            hi = values[int((NR + 2) / 2)]
            printf "%.12f", (lo + hi) / 2
        }
    '
}

measure() {
    local sample p elapsed middle i actual_threads=0
    local -a times=()
    run_once "$@" > /dev/null
    for ((i = 0; i < RUNS; ++i)); do
        sample="$(run_once "$@")"
        read -r p elapsed _ <<< "$sample"
        if ((actual_threads != 0 && p != actual_threads)); then
            echo "OpenMP team size changed between runs." >&2
            return 1
        fi
        actual_threads="$p"
        times+=("$elapsed")
    done
    middle="$(printf '%s\n' "${times[@]}" | median)"
    printf '%s %s\n' "$actual_threads" "$middle"
}

mkdir -p "$OUT"
{
    echo 'generator,npoints,seed,analytical,estimate,abs_error'
    for n in "${accuracy_sizes[@]}"; do
        for seed in "${seeds[@]}"; do
            sample="$(run_once mcg59 "$n" seq 1 "$seed")"
            read -r _ _ analytical estimate error <<< "$sample"
            printf 'mcg59,%s,%s,%s,%s,%s\n' "$n" "$seed" "$analytical" "$estimate" "$error"
        done
        sample="$(run_once sobol "$n" seq 1)"
        read -r _ _ analytical estimate error <<< "$sample"
        printf 'sobol,%s,,%s,%s,%s\n' "$n" "$analytical" "$estimate" "$error"
    done
} > "$OUT/accuracy.csv"

{
    echo 'generator,npoints,seed,requested_threads,threads,t_seq_s,t_par_s,speedup,efficiency'
    for generator in mcg59 sobol; do
        seed_arg=()
        if [[ "$generator" == mcg59 ]]; then
            seed_arg=("${seeds[0]}")
        fi
        for n in "${scaling_sizes[@]}"; do
            timing="$(measure "$generator" "$n" seq 1 "${seed_arg[@]}")"
            read -r _ seq <<< "$timing"
            for requested in "${teams[@]}"; do
                timing="$(measure "$generator" "$n" omp "$requested" "${seed_arg[@]}")"
                read -r p par <<< "$timing"
                awk -v g="$generator" -v n="$n" -v seed="${seed_arg[0]:-}" \
                    -v requested="$requested" -v p="$p" -v seq="$seq" -v par="$par" '
                    BEGIN {
                        speedup = seq / par
                        printf "%s,%s,%s,%d,%d,%.12f,%.12f,%.6f,%.6f\n",
                               g, n, seed, requested, p, seq, par, speedup, speedup / p
                    }'
            done
        done
    done
} > "$OUT/scaling.csv"
