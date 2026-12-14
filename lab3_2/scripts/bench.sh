#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."
export LC_ALL=C

repeats=${REPEATS:-5}
read -r -a sizes <<< "${N_LIST:-192 768 1536 2304}"
read -r -a processes <<< "${P_LIST:-1 4 9}"
read -r -a mpi_flags <<< "${MPI_FLAGS:-}"
mpi_launcher=${MPI_LAUNCHER:-mpirun}

if [[ ! $repeats =~ ^[1-9][0-9]*$ ]]; then
    printf 'REPEATS должно быть положительным целым числом.\n' >&2
    exit 1
fi

make --no-print-directory >&2
samples=$(mktemp)
trap 'rm -f -- "$samples"' EXIT

read_result() {
    local line=$1 expected_prefix=$2

    if [[ $line =~ ^"$expected_prefix"\ seconds=([0-9]+\.[0-9]+)\ checksum=([0-9a-f]{16})$ ]]; then
        seconds=${BASH_REMATCH[1]}
        checksum=${BASH_REMATCH[2]}
    else
        printf 'Не удалось прочитать результат: %s\n' "$line" >&2
        return 1
    fi
}

for n in "${sizes[@]}"; do
    for ((run = 1; run <= repeats; ++run)); do
        printf 'N=%s, повтор %s/%s\n' "$n" "$run" "$repeats" >&2
        result=$(./matmul seq "$n")
        read_result "$result" "mode=seq n=$n p=1"
        expected_checksum=$checksum
        printf '%s 0 %s\n' "$n" "$seconds" >> "$samples"

        for p in "${processes[@]}"; do
            result=$("$mpi_launcher" "${mpi_flags[@]}" -np "$p" ./matmul cannon "$n")
            read_result "$result" "mode=cannon n=$n p=$p"
            if [[ $checksum != "$expected_checksum" ]]; then
                printf 'Контрольные суммы расходятся при N=%s, p=%s.\n' "$n" "$p" >&2
                exit 1
            fi
            printf '%s %s %s\n' "$n" "$p" "$seconds" >> "$samples"
        done
    done
done

sort -k1,1n -k2,2n -k3,3n "$samples" | awk '
    function print_group(    median) {
        if (count == 0) {
            return
        }
        median = (times[int((count + 1) / 2)] + times[int((count + 2) / 2)]) / 2
        if (p == 0) {
            sequential = median
        } else if (median > 0) {
            printf "%d,%d,%.9f,%.9f,%.4f\n", n, p, sequential, median, sequential / median
        } else {
            printf "%d,%d,%.9f,%.9f,NA\n", n, p, sequential, median
        }
    }

    BEGIN { print "n,p,t_seq_s,t_p_s,speedup" }

    $1 != n || $2 != p {
        print_group()
        n = $1
        p = $2
        count = 0
    }

    { times[++count] = $3 }

    END { print_group() }
'
