#include "output.h"

#include <inttypes.h>
#include <stdio.h>

static uint64_t matrix_checksum(const double *matrix, int n)
{
    uint64_t hash = UINT64_C(14695981039346656037);
    size_t elements = (size_t)n * n;
    for (size_t index = 0; index < elements; ++index) {
        hash ^= (uint64_t)(int64_t)matrix[index];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

void print_result(int n, int grid_side, double seconds, const double *matrix)
{
    int processes = grid_side == 0 ? 1 : grid_side * grid_side;
    const char *mode = grid_side == 0 ? "seq" : "cannon";
    printf("mode=%s n=%d p=%d seconds=%.9f checksum=%016" PRIx64 "\n",
           mode, n, processes, seconds, matrix_checksum(matrix, n));
}

void print_allocation_error(void)
{
    fprintf(stderr, "Не удалось выделить память для матриц или блоков.\n");
}
