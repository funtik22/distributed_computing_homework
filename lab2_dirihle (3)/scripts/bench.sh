#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."
make

export OMP_PLACES=${OMP_PLACES:-cores}
export OMP_PROC_BIND=${OMP_PROC_BIND:-close}

eps=${EPS:-1e-6}
max_iter=${MAX_ITER:-100000}
repeats=${REPEATS:-3}
output=${1:-results/bench.csv}
mkdir -p -- "$(dirname -- "$output")"
tmp=$(mktemp "${output}.XXXXXX")
trap 'rm -f -- "$tmp"' EXIT

record() {
    local study=$1 run=$2 mode=$3 n=$4 block=$5 requested=$6
    local stats field threads iterations max_delta converged seconds

    stats=$(./program "$mode" "$n" "$block" "$block" "$requested" "$eps" "$max_iter")
    for field in $stats; do
        case "$field" in
            threads=*) threads=${field#*=} ;;
            iterations=*) iterations=${field#*=} ;;
            max_delta=*) max_delta=${field#*=} ;;
            converged=*) converged=${field#*=} ;;
            seconds=*) seconds=${field#*=} ;;
        esac
    done
    if [[ $converged != 1 ]]; then
        printf 'Точность не достигнута (%s)\n' "$stats" >&2
        return 1
    fi
    printf '%s,%s,%s,%s,%s,%s,%s,%s,%s,%s\n' "$study" "$n" "$block" \
        "$mode" "$requested" "$threads" "$run" "$iterations" "$max_delta" "$seconds"
}

printf 'study,n,block,mode,requested_threads,threads,run,iterations,max_delta,seconds\n' > "$tmp"
for ((run = 1; run <= repeats; ++run)); do
    for n in 129 257 385; do
        printf 'Масштабирование N=%s, повтор %s/%s\n' "$n" "$run" "$repeats" >&2
        record scaling "$run" seq "$n" 24 1 >> "$tmp"
        for threads in 1 2 4 6; do
            record scaling "$run" omp "$n" 24 "$threads" >> "$tmp"
        done
    done
    printf 'Варьирование блока N=385, повтор %s/%s\n' "$run" "$repeats" >&2
    for block in 8 16 24 48 96; do
        record blocks "$run" omp 385 "$block" 6 >> "$tmp"
    done
done
mv -- "$tmp" "$output"
