#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."
make

repeats=${REPEATS:-5}
launcher=${MPIEXEC:-mpirun}
read -r -a mpi_flags <<< "${MPIEXEC_FLAGS:-}"
read -r -a sizes <<< "${SIZES:-513x769 2049x3073 4097x6145}"
read -r -a process_counts <<< "${PROCESSES:-1 2 4 6}"
output=${1:-results/bench.csv}

if [[ ! $repeats =~ ^[1-9][0-9]*$ ]]; then
    printf 'REPEATS должен быть положительным целым числом\n' >&2
    exit 1
fi
for p in "${process_counts[@]}"; do
    if [[ ! $p =~ ^[1-9][0-9]*$ ]]; then
        printf 'Некорректное число процессов: %s\n' "$p" >&2
        exit 1
    fi
done

mkdir -p -- "$(dirname -- "$output")"
tmp=$(mktemp "${output}.XXXXXX")
trap 'rm -f -- "$tmp"' EXIT

record() {
    local mode=$1 m=$2 n=$3 p=$4 run=$5
    local stats prefix seconds checksum
    stats=$("$launcher" "${mpi_flags[@]}" -np "$p" ./matvec "$mode" "$m" "$n")
    prefix="mode=$mode m=$m n=$n processes=$p"
    if [[ $stats != "$prefix "* ]]; then
        printf 'Неожиданный вывод: %s\n' "$stats" >&2
        return 1
    fi
    stats=${stats#"$prefix "}
    if [[ ! $stats =~ ^seconds=([0-9]+\.[0-9]+)\ checksum=([0-9a-f]{16})$ ]]; then
        printf 'Неожиданный формат замера: %s\n' "$stats" >&2
        return 1
    fi
    seconds=${BASH_REMATCH[1]}
    checksum=${BASH_REMATCH[2]}
    if [[ $mode == seq ]]; then
        reference_checksum=$checksum
    elif [[ $checksum != "$reference_checksum" ]]; then
        printf 'Контрольные суммы различаются для %s %sx%s, p=%s\n' \
            "$mode" "$m" "$n" "$p" >&2
        return 1
    fi
    printf '%s,%s,%s,%s,%s,%s,%s\n' "$mode" "$m" "$n" "$p" "$run" "$seconds" "$checksum"
}

printf 'mode,m,n,processes,run,seconds,checksum\n' > "$tmp"
for ((run = 1; run <= repeats; ++run)); do
    for size in "${sizes[@]}"; do
        if [[ ! $size =~ ^([1-9][0-9]*)x([1-9][0-9]*)$ ]]; then
            printf 'Некорректный размер: %s\n' "$size" >&2
            exit 1
        fi
        m=${BASH_REMATCH[1]}
        n=${BASH_REMATCH[2]}
        printf 'Матрица %s, повтор %s/%s\n' "$size" "$run" "$repeats" >&2
        record seq "$m" "$n" 1 "$run" >> "$tmp"
        for p in "${process_counts[@]}"; do
            for mode in rows cols blocks; do
                record "$mode" "$m" "$n" "$p" "$run" >> "$tmp"
            done
        done
    done
done
mv -- "$tmp" "$output"
