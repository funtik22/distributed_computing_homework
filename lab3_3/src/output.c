#include <stdio.h>

#include "output.h"

void print_result(const Config *cfg, const Topology *topology, int processes,
                  const SolveResult *result)
{
    printf("mode=%s n=%d processes=%d proc_rows=%d proc_cols=%d "
           "iterations=%d max_delta=%.17g converged=%d seconds=%.9f\n",
           cfg->parallel ? "mpi" : "seq", cfg->n, processes,
           topology->dims[0], topology->dims[1], result->iterations,
           result->max_delta, (int)result->converged, result->seconds);
}
