#include <mpi.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

#include "benchmark.h"
#include "matvec.h"
#include "parallel.h"

static void print_result(const Config *cfg, int processes, const double *y,
                         double elapsed)
{
    uint64_t checksum = UINT64_C(14695981039346656037);
    for (int i = 0; i < cfg->m; ++i) {
        const int64_t scaled = (int64_t)(y[i] * 262144.0);
        checksum = (checksum ^ (uint64_t)scaled) * UINT64_C(1099511628211);
    }
    printf("mode=%s m=%d n=%d processes=%d seconds=%.9f checksum=%016" PRIx64 "\n",
           mode_name(cfg->mode), cfg->m, cfg->n, processes, elapsed, checksum);
}

void benchmark_run(const Config *cfg, int rank, int processes)
{
    double *a = NULL;
    double *x = NULL;
    double *y = NULL;
    if (rank == 0) {
        a = allocate_array((size_t)cfg->m * cfg->n, sizeof(*a));
        x = allocate_array(cfg->n, sizeof(*x));
        y = allocate_array(cfg->m, sizeof(*y));
        generate_input(a, x, cfg->m, cfg->n);
    }

    double elapsed;
    if (cfg->mode == MODE_SEQ) {
        const double start = MPI_Wtime();
        multiply_block(a, x, y, cfg->m, cfg->n);
        elapsed = MPI_Wtime() - start;
    } else {
        MPI_Barrier(MPI_COMM_WORLD);
        const double start = MPI_Wtime();
        multiply_parallel(cfg, rank, processes, a, x, y);
        const double local_elapsed = MPI_Wtime() - start;
        MPI_Reduce(&local_elapsed, &elapsed, 1, MPI_DOUBLE, MPI_MAX, 0,
                   MPI_COMM_WORLD);
    }

    if (rank == 0) {
        print_result(cfg, processes, y, elapsed);
    }
    free(y);
    free(x);
    free(a);
}
