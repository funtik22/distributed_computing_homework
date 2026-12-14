#include <math.h>
#include <stddef.h>

#include "solver.h"

static double sweep_block(Grid *grid)
{
    const size_t stride = grid->stride;
    double *u = grid->u;
    const double *source = grid->scaled_source;
    double max_delta = 0.0;

    for (int row = 1; row <= grid->rows; ++row) {
        for (int col = 1; col <= grid->cols; ++col) {
            const size_t index = row * stride + col;
            const double old = u[index];
            u[index] = 0.25 * (u[index - stride] + u[index + stride] +
                               u[index - 1] + u[index + 1] - source[index]);
            const double delta = fabs(u[index] - old);
            if (delta > max_delta) {
                max_delta = delta;
            }
        }
    }
    return max_delta;
}

SolveResult solve(Grid *grid, const Config *cfg, const Topology *topology)
{
    SolveResult result = {0};

    if (cfg->parallel) {
        MPI_Barrier(topology->comm);
    }
    const double start = MPI_Wtime();
    do {
        if (cfg->parallel) {
            exchange_old(topology, grid);
            receive_wave(topology, grid);
        }

        const double local_delta = sweep_block(grid);

        if (cfg->parallel) {
            send_wave(topology, grid);
            MPI_Allreduce(&local_delta, &result.max_delta, 1, MPI_DOUBLE, MPI_MAX,
                          topology->comm);
        } else {
            result.max_delta = local_delta;
        }
        ++result.iterations;
        result.converged = result.max_delta <= cfg->eps;
    } while (!result.converged && result.iterations < cfg->max_iterations);

    const double elapsed = MPI_Wtime() - start;
    if (cfg->parallel) {
        MPI_Reduce(&elapsed, &result.seconds, 1, MPI_DOUBLE, MPI_MAX, 0, topology->comm);
    } else {
        result.seconds = elapsed;
    }
    return result;
}
