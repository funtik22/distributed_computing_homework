#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."
make
export LC_ALL=C

repeats=${REPEATS:-3}
eps=${EPS:-1e-6}
max_iter=${MAX_ITER:-100000}
launcher=${MPIEXEC:-mpirun}
read -r -a mpi_flags <<< "${MPIEXEC_FLAGS:-}"
read -r -a sizes <<< "${SIZES:-65 129 257}"
read -r -a process_counts <<< "${PROCESSES:-1 2 4 6}"
output=${1:-results/bench.csv}

if [[ ! $repeats =~ ^[1-9][0-9]*$ ]]; then
    printf 'REPEATS должен быть положительным целым числом\n' >&2
    exit 1
fi

mkdir -p -- "$(dirname -- "$output")"
tmp=$(mktemp "${output}.XXXXXX")
trap 'rm -f -- "$tmp"' EXIT

record() {
    local mode=$1 n=$2 p=$3 run=$4
    local stats prefix rows cols iterations delta converged seconds

    stats=$("$launcher" "${mpi_flags[@]}" -np "$p" ./dirichlet_mpi "$mode" "$n" "$eps" "$max_iter")
    prefix="mode=$mode n=$n processes=$p "
    if [[ $stats != "$prefix"* ]]; then
        printf 'Неожиданный вывод: %s\n' "$stats" >&2
        return 1
    fi
    stats=${stats#"$prefix"}
    local pattern='^proc_rows=([0-9]+) proc_cols=([0-9]+) iterations=([0-9]+) max_delta=([^ ]+) converged=([01]) seconds=([0-9]+\.[0-9]+)$'
    if [[ ! $stats =~ $pattern ]]; then
        printf 'Неожиданный формат замера: %s\n' "$stats" >&2
        return 1
    fi
    rows=${BASH_REMATCH[1]}
    cols=${BASH_REMATCH[2]}
    iterations=${BASH_REMATCH[3]}
    delta=${BASH_REMATCH[4]}
    converged=${BASH_REMATCH[5]}
    seconds=${BASH_REMATCH[6]}

    if [[ $mode == seq ]]; then
        reference="$iterations $delta $converged"
    elif [[ "$iterations $delta $converged" != "$reference" ]]; then
        printf 'Результаты seq и mpi различаются для N=%s, p=%s\n' "$n" "$p" >&2
        return 1
    fi

    printf '%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s\n' \
        "$mode" "$n" "$p" "$rows" "$cols" "$eps" "$max_iter" "$run" \
        "$iterations" "$delta" "$converged" "$seconds"
}

printf 'mode,n,processes,proc_rows,proc_cols,eps,max_iter,run,iterations,max_delta,converged,seconds\n' > "$tmp"
for ((run = 1; run <= repeats; ++run)); do
    for n in "${sizes[@]}"; do
        printf 'Сетка %s, повтор %s/%s\n' "$n" "$run" "$repeats" >&2
        record seq "$n" 1 "$run" >> "$tmp"
        for p in "${process_counts[@]}"; do
            record mpi "$n" "$p" "$run" >> "$tmp"
        done
    done
done
mv -- "$tmp" "$output"
