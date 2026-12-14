#include <mpi.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "matvec.h"

void *allocate_array(size_t count, size_t item_size)
{
    const size_t items = count == 0 ? 1 : count;
    void *array = items <= SIZE_MAX / item_size ? malloc(items * item_size) : NULL;
    if (array == NULL) {
        int rank;
        MPI_Comm_rank(MPI_COMM_WORLD, &rank);
        fprintf(stderr, "Rank %d: cannot allocate %zu elements of size %zu\n",
                rank, count, item_size);
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        exit(EXIT_FAILURE);
    }
    return array;
}

static double next_value(uint32_t *state)
{
    *state = *state * UINT32_C(1664525) + UINT32_C(1013904223);
    return ((int)(*state >> 22) - 512) / 512.0;
}

void generate_input(double *a, double *x, int m, int n)
{
    uint32_t state = 1;
    const size_t elements = (size_t)m * n;
    for (size_t i = 0; i < elements; ++i) {
        a[i] = next_value(&state);
    }
    for (int j = 0; j < n; ++j) {
        x[j] = next_value(&state);
    }
}

Slice split_dimension(int length, int parts, int index)
{
    const int base = length / parts;
    const int remainder = length % parts;
    const Slice slice = {
        .count = base + (index < remainder),
        .offset = index * base + (index < remainder ? index : remainder)
    };
    return slice;
}

void pack_block(const double *a, int stride, Slice rows, Slice cols,
                double *packed)
{
    if (rows.count == 0 || cols.count == 0) {
        return;
    }
    const size_t row_bytes = (size_t)cols.count * sizeof(*packed);
    if (cols.count == stride) {
        memcpy(packed, a + (size_t)rows.offset * stride, rows.count * row_bytes);
        return;
    }
    for (int i = 0; i < rows.count; ++i) {
        const double *source = a + (size_t)(rows.offset + i) * stride + cols.offset;
        memcpy(packed + (size_t)i * cols.count, source, row_bytes);
    }
}

void multiply_block(const double *a, const double *x, double *y, int m, int n)
{
    for (int i = 0; i < m; ++i) {
        const double *row = a + (size_t)i * n;
        double sum = 0.0;
        for (int j = 0; j < n; ++j) {
            sum += row[j] * x[j];
        }
        y[i] = sum;
    }
}
